/* Oculus memory runtime (doc/testgen.md section 5.2): the memory mode of a
 * test binary.  Linked next to oc_testrt.c, it replaces malloc, calloc,
 * realloc and free, and checks memcpy, memmove, memset and strcpy; the test
 * binary switches it on with --memory (else every call goes straight to the C
 * library).  The blocks are real, each
 * with a guard zone before and after, and a table records size, state and the
 * place that allocated it.  Per cell it finds:
 *
 *   overflow         a guard zone was written (checked at free and at the end
 *                    of the cell), or memcpy/memmove/memset/strcpy writes past
 *                    the end of a block
 *   double free      free (or realloc) of a block already freed
 *   bad free         free of a pointer inside a block
 *   write after free a freed block is kept filled with 0xDD for a while; a
 *                    changed byte at the end of the cell is a write after free
 *   leak             a block allocated during the call of the function under
 *                    test that is still live at the end of the cell
 *
 * --fail-alloc N makes the Nth allocation of the call return null, to see
 * how the function handles a full heap.  Only blocks allocated while the mode
 * is on are checked; aligned allocations (posix_memalign, aligned new) pass
 * through.  glibc only (__libc_malloc and friends).
 *
 * This file is part of Oculus and copied next to the generated harness. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <execinfo.h>
#include <link.h>
#include <pthread.h>
#include <setjmp.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

extern void *__libc_malloc(size_t size);
extern void *__libc_calloc(size_t count, size_t size);
extern void *__libc_realloc(void *ptr, size_t size);
extern void __libc_free(void *ptr);

#define OC_MEM_GUARD 32          /* bytes before and after a block */
#define OC_MEM_SLOTS (1 << 18)   /* table entries (a power of two) */
#define OC_MEM_RECENT 4096       /* blocks searched for a copy's target */
#define OC_MEM_QUARANTINE 2048   /* freed blocks kept back */
#define OC_MEM_CELL 65536        /* blocks of one cell checked at its end */
#define OC_MEM_FRAMES 6          /* return addresses kept per block */
#define OC_MEM_FRONT 0xFB
#define OC_MEM_BACK 0xFC
#define OC_MEM_FRESH 0xCD
#define OC_MEM_DEAD 0xDD

enum { SLOT_EMPTY, SLOT_LIVE, SLOT_FREED, SLOT_GONE };

typedef struct {
    uintptr_t user;     /* the pointer the program sees */
    size_t size;
    void *site[OC_MEM_FRAMES]; /* the allocating call and its callers */
    int state;
    int in_call;        /* allocated during the call under test */
    int reached;        /* oc_mem_stop: reachable from a root */
} oc_mem_slot;

static oc_mem_slot oc_slots[OC_MEM_SLOTS];
static int oc_slot_used;
static int oc_recent[OC_MEM_RECENT];
static int oc_recent_count;
static int oc_quarantine[OC_MEM_QUARANTINE];
static int oc_quarantine_count;
static int oc_cell_slots[OC_MEM_CELL];
static int oc_cell_count;

static volatile int oc_mem_on;      /* between oc_mem_start and oc_mem_stop */
static volatile int oc_tracking;    /* the binary runs with --memory: track every block */
static volatile int oc_mem_in_call; /* between oc_mem_call(1) and oc_mem_call(0) */
static pthread_t oc_call_thread;     /* the thread that makes the call */
static int oc_fail_at;
static int oc_call_allocs;
static __thread int oc_busy;
static volatile int oc_lock_word;

#define OC_MEM_KEPT 16
/* State that holds block addresses: left out of the scan for roots. */
static struct {
    uintptr_t low;                   /* the span of tracked blocks */
    uintptr_t high;
    const void *kept[OC_MEM_KEPT];   /* what the call returned */
} oc_own = { UINTPTR_MAX, 0, { NULL } };
static int oc_kept_count;
static uintptr_t oc_stack_top;   /* the cell's frame, above the adapter */
static int oc_errors;
static char oc_first[360];

static void oc_lock(void)
{
    while (__sync_lock_test_and_set(&oc_lock_word, 1)) {
        /* spin: the table is only touched for a moment */
    }
}

static void oc_unlock(void)
{
    __sync_lock_release(&oc_lock_word);
}

static void oc_fill(void *target, int byte, size_t count)
{
    volatile unsigned char *out = (volatile unsigned char *)target;
    size_t idx;
    for (idx = 0; idx < count; idx++) {
        out[idx] = (unsigned char)byte;
    }
}

static void oc_move(void *target, const void *source, size_t count)
{
    volatile unsigned char *out = (volatile unsigned char *)target;
    const volatile unsigned char *from = (const volatile unsigned char *)source;
    size_t idx;
    for (idx = 0; idx < count; idx++) {
        out[idx] = from[idx];
    }
}

static int oc_all(const void *start, int byte, size_t count)
{
    const unsigned char *at = (const unsigned char *)start;
    size_t idx;
    for (idx = 0; idx < count; idx++) {
        if (at[idx] != (unsigned char)byte) {
            return 0;
        }
    }
    return 1;
}

/* The C++ library's demangler, when the binary has it (C++). */
extern char *__cxa_demangle(const char *name, char *out, size_t *size, int *status) __attribute__((weak));

/* "name+0x1a" (a binary linked with -rdynamic) or "file+0x11a2" for a code
 * address (addr2line -f -e FILE 0x11a2). */
static void oc_site_text(const void *site, char *buf, size_t size)
{
    Dl_info info;
    memset(&info, 0, sizeof(info));
    if (site != NULL && dladdr(site, &info) != 0) {
        if (info.dli_sname != NULL && info.dli_saddr != NULL) {
            int status = -1;
            char *plain = __cxa_demangle != NULL ? __cxa_demangle(info.dli_sname, NULL, NULL, &status) : NULL;
            snprintf(buf, size, "%s+0x%lx", plain != NULL && status == 0 ? plain : info.dli_sname, (unsigned long)((uintptr_t)site - (uintptr_t)info.dli_saddr));
            __libc_free(plain);
            return;
        }
        if (info.dli_fname != NULL) {
            const char *base = strrchr(info.dli_fname, '/');
            snprintf(buf, size, "%s+0x%lx", base != NULL ? base + 1 : info.dli_fname, (unsigned long)((uintptr_t)site - (uintptr_t)info.dli_fbase));
            return;
        }
    }
    snprintf(buf, size, "%p", site);
}

/* The first frame of an allocation outside this file and the C and C++
 * libraries (operator new, strdup): the code that asked for the block. */
static const void *oc_caller(void *const *frames)
{
    Dl_info mine;
    int idx;
    memset(&mine, 0, sizeof(mine));
    (void)dladdr((const void *)oc_caller, &mine);
    for (idx = 0; idx < OC_MEM_FRAMES && frames[idx] != NULL; idx++) {
        Dl_info info;
        memset(&info, 0, sizeof(info));
        if (dladdr(frames[idx], &info) != 0 && info.dli_fbase == mine.dli_fbase && (info.dli_sname == NULL || strncmp(info.dli_sname, "_Zn", 3) != 0)) {
            if (info.dli_sname == NULL || (strcmp(info.dli_sname, "malloc") != 0 && strcmp(info.dli_sname, "calloc") != 0 && strcmp(info.dli_sname, "realloc") != 0 && strcmp(info.dli_sname, "oc_track") != 0)) {
                return frames[idx];
            }
        }
    }
    return frames[0];
}

static void oc_report(const char *what, const oc_mem_slot *slot, const void *where)
{
    char made[96];
    char now[96];
    oc_errors++;
    if (oc_errors > 1) {
        return;
    }
    oc_site_text(slot != NULL ? oc_caller(slot->site) : NULL, made, sizeof(made));
    oc_site_text(where, now, sizeof(now));
    if (slot != NULL) {
        snprintf(oc_first, sizeof(oc_first), "%s (a block of %lu bytes allocated at %s)%s%s", what, (unsigned long)slot->size, made, where != NULL ? ", at " : "", where != NULL ? now : "");
    } else {
        snprintf(oc_first, sizeof(oc_first), "%s%s%s", what, where != NULL ? " at " : "", where != NULL ? now : "");
    }
}

static unsigned char *oc_base(const oc_mem_slot *slot)
{
    return (unsigned char *)slot->user - OC_MEM_GUARD;
}

static int oc_slot_of(uintptr_t user)
{
    unsigned idx = (unsigned)((user >> 4) * 2654435761u) & (OC_MEM_SLOTS - 1);
    int probe;
    for (probe = 0; probe < OC_MEM_SLOTS; probe++) {
        const oc_mem_slot *slot = &oc_slots[idx];
        if (slot->state == SLOT_EMPTY) {
            return -1;
        }
        if (slot->user == user && slot->state != SLOT_GONE) {
            return (int)idx;
        }
        idx = (idx + 1) & (OC_MEM_SLOTS - 1);
    }
    return -1;
}

static int oc_slot_new(uintptr_t user)
{
    unsigned idx = (unsigned)((user >> 4) * 2654435761u) & (OC_MEM_SLOTS - 1);
    int probe;
    if (oc_slot_used > OC_MEM_SLOTS / 4 * 3) {
        return -1;
    }
    for (probe = 0; probe < OC_MEM_SLOTS; probe++) {
        if (oc_slots[idx].state == SLOT_EMPTY || oc_slots[idx].state == SLOT_GONE) {
            if (oc_slots[idx].state == SLOT_EMPTY) {
                oc_slot_used++;
            }
            return (int)idx;
        }
        idx = (idx + 1) & (OC_MEM_SLOTS - 1);
    }
    return -1;
}

static int oc_guards_intact(const oc_mem_slot *slot)
{
    const unsigned char *base = oc_base(slot);
    return oc_all(base, OC_MEM_FRONT, OC_MEM_GUARD) && oc_all(base + OC_MEM_GUARD + slot->size, OC_MEM_BACK, OC_MEM_GUARD);
}

static void *oc_track(size_t size, const void *site)
{
    unsigned char *base;
    void *frames[OC_MEM_FRAMES + 2];
    int depth;
    int idx;
    if (size > ((size_t)1 << 40)) {
        return NULL;
    }
    base = (unsigned char *)__libc_malloc(size + 2 * OC_MEM_GUARD);
    if (base == NULL) {
        return NULL;
    }
    oc_fill(base, OC_MEM_FRONT, OC_MEM_GUARD);
    oc_fill(base + OC_MEM_GUARD, OC_MEM_FRESH, size);
    oc_fill(base + OC_MEM_GUARD + size, OC_MEM_BACK, OC_MEM_GUARD);
    memset(frames, 0, sizeof(frames));
    depth = backtrace(frames, OC_MEM_FRAMES + 2);
    oc_lock();
    idx = oc_slot_new((uintptr_t)(base + OC_MEM_GUARD));
    if (idx >= 0) {
        oc_mem_slot *slot = &oc_slots[idx];
        slot->user = (uintptr_t)(base + OC_MEM_GUARD);
        slot->size = size;
        {
            int frame;
            int first = 0;
            /* start at the caller of malloc (`site`), past this file's frames */
            while (first < depth && frames[first] != site) {
                first++;
            }
            if (first >= depth) {
                first = depth > 2 ? 2 : 0;
            }
            for (frame = 0; frame < OC_MEM_FRAMES; frame++) {
                slot->site[frame] = first + frame < depth ? frames[first + frame] : NULL;
            }
            if (slot->site[0] == NULL) {
                slot->site[0] = (void *)site;
            }
        }
        slot->state = SLOT_LIVE;
        /* what other threads allocate meanwhile (a sound server's) is theirs */
        slot->in_call = oc_mem_in_call && pthread_equal(pthread_self(), oc_call_thread);
        slot->reached = 0;
        if (slot->user < oc_own.low) {
            oc_own.low = slot->user;
        }
        /* a pointer just past the end (an empty array after a header) holds too */
        if (slot->user + size + 1 > oc_own.high) {
            oc_own.high = slot->user + size + 1;
        }
        oc_recent[oc_recent_count % OC_MEM_RECENT] = idx;
        oc_recent_count++;
        if (oc_cell_count < OC_MEM_CELL) {
            oc_cell_slots[oc_cell_count] = idx;
        }
        oc_cell_count++;
    }
    oc_unlock();
    if (idx < 0) {
        /* the table is full: an untracked block (no guards) */
        __libc_free(base);
        return __libc_malloc(size);
    }
    return base + OC_MEM_GUARD;
}

/* Frees a slot for good (it leaves the quarantine). */
static void oc_release(int idx)
{
    oc_mem_slot *slot = &oc_slots[idx];
    if (slot->state == SLOT_FREED) {
        __libc_free(oc_base(slot));
        slot->state = SLOT_GONE;
    }
}

static void oc_untrack(int idx, const void *where)
{
    oc_mem_slot *slot = &oc_slots[idx];
    if (!oc_guards_intact(slot)) {
        oc_report("overflow: a guard zone was written", slot, where);
    }
    slot->state = SLOT_FREED;
    oc_fill((void *)slot->user, OC_MEM_DEAD, slot->size);
    if (oc_quarantine_count >= OC_MEM_QUARANTINE) {
        oc_release(oc_quarantine[oc_quarantine_count % OC_MEM_QUARANTINE]);
    }
    oc_quarantine[oc_quarantine_count % OC_MEM_QUARANTINE] = idx;
    oc_quarantine_count++;
}

/* The tracked block holding `addr` (its guards included), -1 if none. */
static int oc_holder(uintptr_t addr)
{
    int seen = oc_recent_count < OC_MEM_RECENT ? oc_recent_count : OC_MEM_RECENT;
    int idx;
    for (idx = 1; idx <= seen; idx++) {
        int at = oc_recent[(oc_recent_count - idx) % OC_MEM_RECENT];
        const oc_mem_slot *slot = &oc_slots[at];
        if ((slot->state == SLOT_LIVE || slot->state == SLOT_FREED) && addr >= slot->user && addr < slot->user + slot->size + OC_MEM_GUARD) {
            return at;
        }
    }
    return -1;
}

static int oc_watching(void)
{
    return oc_mem_on && !oc_busy;
}

/* Blocks are tracked from the start when the binary runs with --memory, so
 * a global the unit built before the first cell (a cache's table) is a block
 * the leak scan can follow. */
static int oc_tracks(void)
{
    return oc_tracking && !oc_busy;
}

/* glibc passes argc and argv to the constructors of the program. */
/* The size of glibc's thread descriptor (its pthread keys), 0 if unknown. */
static size_t oc_thread_size;

__attribute__((constructor(101))) static void oc_mem_arguments(int argc, char **argv)
{
    const unsigned int *size;
    int idx;
    oc_busy = 1;
    size = (const unsigned int *)dlsym(RTLD_DEFAULT, "_thread_db_sizeof_pthread");
    oc_busy = 0;
    if (size != NULL) {
        oc_thread_size = *size;
    }
    for (idx = 1; argv != NULL && idx < argc; idx++) {
        if (strcmp(argv[idx], "--memory") == 0 || strcmp(argv[idx], "--fail-alloc") == 0) {
            oc_tracking = 1;
        }
    }
}

static void oc_free_at(void *ptr, const void *where)
{
    int idx;
    if (ptr == NULL) {
        return;
    }
    oc_lock();
    idx = oc_slot_of((uintptr_t)ptr);
    if (idx >= 0) {
        if (oc_slots[idx].state == SLOT_FREED) {
            oc_report("double free", &oc_slots[idx], where);
        } else {
            oc_untrack(idx, where);
        }
        oc_unlock();
        return;
    }
    if (oc_watching()) {
        int inside = oc_holder((uintptr_t)ptr);
        if (inside >= 0) {
            oc_report(oc_slots[inside].state == SLOT_FREED ? "free of a pointer into a freed block" : "free of a pointer inside a block", &oc_slots[inside], where);
            oc_unlock();
            return;
        }
    }
    oc_unlock();
    __libc_free(ptr);
}

static int oc_fails_now(void)
{
    if (!oc_mem_in_call) {
        return 0;
    }
    oc_call_allocs++;
    return oc_fail_at > 0 && oc_call_allocs == oc_fail_at;
}

void *malloc(size_t size)
{
    void *out;
    if (!oc_tracks()) {
        return __libc_malloc(size);
    }
    if (oc_fails_now()) {
        return NULL;
    }
    oc_busy = 1;
    out = oc_track(size, __builtin_return_address(0));
    oc_busy = 0;
    return out;
}

void *calloc(size_t count, size_t size)
{
    void *out;
    if (!oc_tracks()) {
        return __libc_calloc(count, size);
    }
    if (size != 0 && count > (size_t)-1 / size) {
        return NULL;
    }
    if (oc_fails_now()) {
        return NULL;
    }
    oc_busy = 1;
    out = oc_track(count * size, __builtin_return_address(0));
    if (out != NULL) {
        oc_fill(out, 0, count * size);
    }
    oc_busy = 0;
    return out;
}

void free(void *ptr)
{
    if (oc_busy) {
        __libc_free(ptr);
        return;
    }
    oc_busy = 1;
    oc_free_at(ptr, __builtin_return_address(0));
    oc_busy = 0;
}

void *realloc(void *ptr, size_t size)
{
    int idx;
    void *out;
    const void *where = __builtin_return_address(0);
    if (ptr == NULL) {
        if (!oc_tracks()) {
            return __libc_malloc(size);
        }
        if (oc_fails_now()) {
            return NULL;
        }
        oc_busy = 1;
        out = oc_track(size, where);
        oc_busy = 0;
        return out;
    }
    if (oc_busy) {
        return __libc_realloc(ptr, size);
    }
    oc_busy = 1;
    oc_lock();
    idx = oc_slot_of((uintptr_t)ptr);
    oc_unlock();
    if (idx < 0) {
        oc_busy = 0;
        return __libc_realloc(ptr, size);
    }
    if (oc_slots[idx].state == SLOT_FREED) {
        oc_lock();
        oc_report("realloc of a freed block", &oc_slots[idx], where);
        oc_unlock();
        oc_busy = 0;
        return NULL;
    }
    if (size == 0) {
        oc_free_at(ptr, where);
        oc_busy = 0;
        return NULL;
    }
    if (oc_fails_now()) {
        oc_busy = 0;
        return NULL;
    }
    out = oc_track(size, where);
    if (out != NULL) {
        size_t old = oc_slots[idx].size;
        oc_move(out, ptr, old < size ? old : size);
        oc_free_at(ptr, where);
    }
    oc_busy = 0;
    return out;
}

/* ----------------------------------------------------- checked copies */

typedef void *(*oc_copy_fn)(void *, const void *, size_t);
typedef void *(*oc_set_fn)(void *, int, size_t);
typedef char *(*oc_strcpy_fn)(char *, const char *);

static void *oc_next(const char *name)
{
    void *found;
    oc_busy++;
    found = dlsym(RTLD_NEXT, name);
    oc_busy--;
    return found;
}

static void oc_check_write(const void *target, size_t count, const char *what, const void *where)
{
    int idx;
    if (!oc_watching() || count == 0) {
        return;
    }
    oc_busy = 1;
    oc_lock();
    idx = oc_holder((uintptr_t)target);
    if (idx >= 0) {
        const oc_mem_slot *slot = &oc_slots[idx];
        size_t offset = (uintptr_t)target - slot->user;
        char text[96];
        if (slot->state == SLOT_FREED) {
            snprintf(text, sizeof(text), "%s of %lu bytes into a freed block", what, (unsigned long)count);
            oc_report(text, slot, where);
        } else if (offset + count > slot->size) {
            snprintf(text, sizeof(text), "%s of %lu bytes at offset %lu: overflow", what, (unsigned long)count, (unsigned long)offset);
            oc_report(text, slot, where);
        }
    }
    oc_unlock();
    oc_busy = 0;
}

void *memcpy(void *target, const void *source, size_t count)
{
    static oc_copy_fn real;
    oc_check_write(target, count, "memcpy", __builtin_return_address(0));
    if (real == NULL && !oc_busy) {
        real = (oc_copy_fn)oc_next("memcpy");
    }
    if (real == NULL) {
        oc_move(target, source, count);
        return target;
    }
    return real(target, source, count);
}

void *memmove(void *target, const void *source, size_t count)
{
    static oc_copy_fn real;
    oc_check_write(target, count, "memmove", __builtin_return_address(0));
    if (real == NULL && !oc_busy) {
        real = (oc_copy_fn)oc_next("memmove");
    }
    if (real == NULL) {
        /* only while the real one is looked up: copy through no buffer */
        if ((uintptr_t)target < (uintptr_t)source) {
            oc_move(target, source, count);
        } else {
            size_t idx;
            for (idx = count; idx > 0; idx--) {
                ((volatile unsigned char *)target)[idx - 1] = ((const volatile unsigned char *)source)[idx - 1];
            }
        }
        return target;
    }
    return real(target, source, count);
}

void *memset(void *target, int byte, size_t count)
{
    static oc_set_fn real;
    oc_check_write(target, count, "memset", __builtin_return_address(0));
    if (real == NULL && !oc_busy) {
        real = (oc_set_fn)oc_next("memset");
    }
    if (real == NULL) {
        oc_fill(target, byte, count);
        return target;
    }
    return real(target, byte, count);
}

char *strcpy(char *target, const char *source)
{
    static oc_strcpy_fn real;
    size_t len = 0;
    while (source[len] != '\0') {
        len++;
    }
    oc_check_write(target, len + 1, "strcpy", __builtin_return_address(0));
    if (real == NULL && !oc_busy) {
        real = (oc_strcpy_fn)oc_next("strcpy");
    }
    if (real == NULL) {
        oc_move(target, source, len + 1);
        return target;
    }
    return real(target, source);
}

/* ----------------------------------------------- the test runtime's hooks */

void oc_mem_start(int fail_at, const void *stack_top)
{
    oc_stack_top = (uintptr_t)stack_top;
    oc_lock();
    oc_errors = 0;
    oc_first[0] = '\0';
    oc_fail_at = fail_at;
    oc_call_allocs = 0;
    oc_mem_in_call = 0;
    oc_cell_count = 0;
    oc_kept_count = 0;
    oc_unlock();
    oc_mem_on = 1;
}

/* The adapter keeps what the call returned: the caller owns it, so it and
 * what it points to are no leak. */
void oc_mem_own(const void *ptr)
{
    if (oc_mem_on && oc_kept_count < OC_MEM_KEPT) {
        oc_own.kept[oc_kept_count++] = ptr;
    }
}

/* ------------------------------------------------- reachability (leaks) */

/* When the call returns, every block it allocated that nothing points to is
 * a leak: the roots are the stack of the test (the adapter's locals and what
 * the call returned, the registers spilled by setjmp), the globals and
 * thread_local variables of the program and its libraries, the blocks
 * allocated before the call (a fixture, a factory's object) and the
 * pointers the adapter kept.  A pointer into a block counts (a refcounted
 * string's header comes first).  Conservative: any word that looks like an
 * address of a block keeps it. */

typedef struct {
    uintptr_t user;
    size_t size;
    int idx;
} oc_span;

typedef struct {
    oc_span *spans;     /* the live blocks of the cell, by address */
    int span_count;
    int *stack;         /* blocks to scan */
    int count;
    int room;
} oc_marks;


static int oc_span_order(const void *one, const void *two)
{
    uintptr_t left = ((const oc_span *)one)->user;
    uintptr_t right = ((const oc_span *)two)->user;
    return left < right ? -1 : (left > right ? 1 : 0);
}

/* Marks the live block holding `word`, if any. */
static void oc_mark_word(uintptr_t word, oc_marks *marks)
{
    int low = 0;
    int high = marks->span_count - 1;
    int found = -1;
    if (word < oc_own.low || word >= oc_own.high) {
        return;
    }
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (marks->spans[mid].user <= word) {
            found = mid;
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    if (found < 0 || word > marks->spans[found].user + marks->spans[found].size) {
        return;
    }
    found = marks->spans[found].idx;
    if (oc_slots[found].reached) {
        return;
    }
    oc_slots[found].reached = 1;
    if (marks->count == marks->room) {
        int room = marks->room > 0 ? marks->room * 2 : 1024;
        int *grown = (int *)__libc_realloc(marks->stack, sizeof(int) * (size_t)room);
        if (grown == NULL) {
            return;
        }
        marks->stack = grown;
        marks->room = room;
    }
    marks->stack[marks->count++] = found;
}

static void oc_mark_range(const void *start, size_t bytes, oc_marks *marks)
{
    uintptr_t at = ((uintptr_t)start + sizeof(uintptr_t) - 1) & ~(uintptr_t)(sizeof(uintptr_t) - 1);
    uintptr_t end = (uintptr_t)start + bytes;
    uintptr_t slots_low = (uintptr_t)oc_slots;
    uintptr_t slots_high = slots_low + sizeof(oc_slots);
    uintptr_t own_low = (uintptr_t)&oc_own;
    uintptr_t own_high = own_low + sizeof(oc_own);
    for (; at + sizeof(uintptr_t) <= end; at += sizeof(uintptr_t)) {
        if (at >= slots_low && at < slots_high) {
            at = slots_high - sizeof(uintptr_t);
            continue;
        }
        if (at >= own_low && at < own_high) {
            continue;
        }
        oc_mark_word(*(const uintptr_t *)at, marks);
    }
}

/* The writable segments of the program and of every library loaded (their
 * globals: a stdio buffer, a library dlopen loaded) are roots. */
static int oc_mark_globals(struct dl_phdr_info *info, size_t size, void *data)
{
    int idx;
    (void)size;
    for (idx = 0; idx < info->dlpi_phnum; idx++) {
        const ElfW(Phdr) *seg = &info->dlpi_phdr[idx];
        if (seg->p_type == PT_LOAD && (seg->p_flags & PF_W) != 0) {
            oc_mark_range((const void *)(info->dlpi_addr + seg->p_vaddr), seg->p_memsz, (oc_marks *)data);
        }
        /* this thread's thread_local variables of the object */
        if (seg->p_type == PT_TLS && info->dlpi_tls_data != NULL) {
            oc_mark_range(info->dlpi_tls_data, seg->p_memsz, (oc_marks *)data);
        }
    }
    return 0;
}

static void oc_drain(oc_marks *marks)
{
    while (marks->count > 0) {
        const oc_mem_slot *slot = &oc_slots[marks->stack[--marks->count]];
        oc_mark_range((const void *)slot->user, slot->size, marks);
    }
}

/* A block of the call nothing reached yet. */
static int oc_unreached(const oc_marks *marks)
{
    int pos;
    for (pos = 0; pos < marks->span_count; pos++) {
        const oc_mem_slot *slot = &oc_slots[marks->spans[pos].idx];
        if (slot->in_call && !slot->reached) {
            return 1;
        }
    }
    return 0;
}

static void oc_reach(uintptr_t stack_low, const void *regs, size_t regs_size)
{
    oc_marks marks;
    int whole = oc_cell_count > OC_MEM_CELL;
    int count = whole ? OC_MEM_SLOTS : oc_cell_count;
    int pos;
    memset(&marks, 0, sizeof(marks));
    marks.spans = (oc_span *)__libc_malloc(sizeof(oc_span) * (size_t)(count > 0 ? count : 1));
    if (marks.spans == NULL) {
        return;
    }
    for (pos = 0; pos < count; pos++) {
        int idx = whole ? pos : oc_cell_slots[pos];
        const oc_mem_slot *slot = &oc_slots[idx];
        if (slot->state == SLOT_LIVE) {
            marks.spans[marks.span_count].user = slot->user;
            marks.spans[marks.span_count].size = slot->size;
            marks.spans[marks.span_count].idx = idx;
            marks.span_count++;
        }
    }
    qsort(marks.spans, (size_t)marks.span_count, sizeof(oc_span), oc_span_order);
    for (pos = 0; pos < marks.span_count; pos++) {
        if (!oc_slots[marks.spans[pos].idx].in_call) {
            oc_mark_word(marks.spans[pos].user, &marks);
        }
    }
    for (pos = 0; pos < oc_kept_count; pos++) {
        oc_mark_word((uintptr_t)oc_own.kept[pos], &marks);
    }
    if (stack_low != 0 && oc_stack_top > stack_low) {
        oc_mark_range((const void *)stack_low, oc_stack_top - stack_low, &marks);
    }
    oc_mark_range(regs, regs_size, &marks);
    (void)dl_iterate_phdr(oc_mark_globals, &marks);
    /* the environment (setenv keeps the strings it is given) and the
     * thread's pthread keys (pthread_setspecific, OpenSSL's state) */
    for (pos = 0; environ != NULL && environ[pos] != NULL; pos++) {
        oc_mark_word((uintptr_t)environ[pos], &marks);
    }
    if (oc_thread_size > 0) {
        oc_mark_range((const void *)pthread_self(), oc_thread_size, &marks);
    }
    oc_drain(&marks);
    if (oc_unreached(&marks)) {
        /* still candidates: the blocks from before the cell (the unit's
         * globals built at start, the harness') are roots too */
        int idx;
        for (idx = 0; idx < OC_MEM_SLOTS; idx++) {
            const oc_mem_slot *slot = &oc_slots[idx];
            if (slot->state == SLOT_LIVE && !slot->in_call) {
                oc_mark_range((const void *)slot->user, slot->size, &marks);
            }
        }
        oc_drain(&marks);
    }
    __libc_free(marks.stack);
    __libc_free(marks.spans);
}

/* Right after the call (0): what is reachable now is the caller's. */
__attribute__((noinline)) void oc_mem_mark(int in_call, const void *caller_frame)
{
    if (!in_call && oc_mem_in_call && oc_mem_on && !oc_busy) {
        jmp_buf regs;
        oc_mem_in_call = 0;
        oc_busy = 1;
        /* setjmp leaves the signal mask part as it was: stale words */
        oc_fill(&regs, 0, sizeof(regs));
        (void)setjmp(regs);
        oc_lock();
        /* from oc_mem_call's frame up: the adapter's frame; not the dead
         * frames of the call below it, whose stale words would hide a leak */
        oc_reach((uintptr_t)caller_frame, &regs, sizeof(regs));
        oc_unlock();
        oc_busy = 0;
        return;
    }
    if (in_call) {
        oc_call_thread = pthread_self();
    }
    oc_mem_in_call = in_call;
}

/* The findings of the cell: errors (the first one described in `text`) and
 * the blocks of the call still live. */
void oc_mem_stop(int *errors, int *leaks, long long *leaked, char *text, size_t size)
{
    int idx;
    int first_leak = -1;
    oc_busy = 1;
    oc_mem_on = 0;
    oc_mem_in_call = 0;
    *leaks = 0;
    *leaked = 0;
    oc_lock();
    {
    int whole = oc_cell_count > OC_MEM_CELL;
    int count = whole ? OC_MEM_SLOTS : oc_cell_count;
    int pos;
    for (pos = 0; pos < count; pos++) {
        oc_mem_slot *slot;
        idx = whole ? pos : oc_cell_slots[pos];
        slot = &oc_slots[idx];
        if (slot->state == SLOT_LIVE) {
            if (!oc_guards_intact(slot)) {
                oc_report("overflow: a guard zone was written", slot, NULL);
                /* reported once */
                oc_fill(oc_base(slot), OC_MEM_FRONT, OC_MEM_GUARD);
                oc_fill(oc_base(slot) + OC_MEM_GUARD + slot->size, OC_MEM_BACK, OC_MEM_GUARD);
            }
            if (slot->in_call && !slot->reached) {
                (*leaks)++;
                *leaked += (long long)slot->size;
                if (first_leak < 0) {
                    first_leak = idx;
                }
            }
            slot->in_call = 0;
            slot->reached = 0;
        } else if (slot->state == SLOT_FREED && !oc_all((const void *)slot->user, OC_MEM_DEAD, slot->size)) {
            oc_report("write after free", slot, NULL);
            oc_fill((void *)slot->user, OC_MEM_DEAD, slot->size);
        }
    }
    }
    oc_unlock();
    *errors = oc_errors;
    if (oc_errors > 0) {
        snprintf(text, size, "%s", oc_first);
    } else if (first_leak >= 0) {
        char made[96];
        char from[96];
        const void *const *frames = (const void *const *)oc_slots[first_leak].site;
        const void *site = oc_caller(oc_slots[first_leak].site);
        int frame = 0;
        while (frame + 1 < OC_MEM_FRAMES && frames[frame] != site) {
            frame++;
        }
        oc_site_text(site, made, sizeof(made));
        if (frame + 1 < OC_MEM_FRAMES && frames[frame + 1] != NULL) {
            oc_site_text(frames[frame + 1], from, sizeof(from));
            snprintf(text, size, "%d block(s), %lld bytes not freed (the first allocated at %s, called from %s)", *leaks, *leaked, made, from);
        } else {
            snprintf(text, size, "%d block(s), %lld bytes not freed (the first allocated at %s)", *leaks, *leaked, made);
        }
    } else if (size > 0) {
        text[0] = '\0';
    }
    oc_busy = 0;
}
