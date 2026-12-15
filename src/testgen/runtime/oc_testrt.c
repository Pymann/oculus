/* Oculus test runtime (doc/testgen.md).  Linked with a generated harness, it is
 * the test binary:
 *
 *   <binary> --suite FILE [--record] [--result FILE] [--no-fork] [--quiet]
 *            [--memory] [--fail-alloc N]
 *
 * It reads the YAML suite, expands each function's parameter matrix into cells
 * (combine: each | pairwise | full), runs every cell through the harness'
 * adapter and compares the outputs with the expectation tensors of the suite:
 * `returns`, `outputs.<name>` and `calls.<stub>`, dense (nested lists, one axis
 * per level) or sparse (`- { at: [i, j], value: v }`), and the property
 * `returns_in`; floating point exactly or within `tolerance`.
 * --record writes the observed outputs into the suite instead, as the tensors of
 * every function whose oracle is not `specified`.
 *
 * --memory (the binary linked with oc_memrt.c) checks each cell's heap: an
 * overflow, a double or bad free, a write after free fail the run; blocks the
 * call leaves allocated are counted as leaks.  --fail-alloc N lets the Nth
 * allocation of each call fail.
 *
 * Exit code: 0 every checked cell passed, 1 a cell failed, crashed or timed
 * out, 2 error.  A cell whose function calls exit() is not a crash: the exit
 * code is recorded (`exits:`) and checked like an output.
 *
 * Only a fixed subset of YAML is read: block mappings, block sequences of flow
 * values, flow mappings and sequences, plain and double-quoted scalars, `#`
 * comments.  This file is part of Oculus and copied next to the harness. */
#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#include "oc_testrt.h"

#include <math.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define OC_MAX_AXES (OC_MAX_ARGS + OC_MAX_STUBS)
#define OC_MAX_VALUES 512
#define OC_MAX_CELLS 100000

/* ------------------------------------------------------------------ helpers */

static void oc_die(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fputs("oc_testrt: ", stderr);
    vfprintf(stderr, fmt, ap);
    fputc('\n', stderr);
    va_end(ap);
    exit(2);
}

static void *oc_alloc(size_t size)
{
    void *mem = calloc(1, size == 0 ? 1 : size);
    if (mem == NULL) {
        oc_die("out of memory");
    }
    return mem;
}

static char *oc_strndup(const char *text, size_t len)
{
    char *copy = (char *)oc_alloc(len + 1);
    memcpy(copy, text, len);
    copy[len] = '\0';
    return copy;
}

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} oc_text;

static void oc_put(oc_text *out, const char *fmt, ...)
{
    va_list ap;
    int need;
    va_start(ap, fmt);
    need = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (need < 0) {
        return;
    }
    if (out->len + (size_t)need + 1 > out->cap) {
        size_t cap = out->cap == 0 ? 256 : out->cap;
        while (out->len + (size_t)need + 1 > cap) {
            cap *= 2;
        }
        out->data = (char *)realloc(out->data, cap);
        if (out->data == NULL) {
            oc_die("out of memory");
        }
        out->cap = cap;
    }
    va_start(ap, fmt);
    vsnprintf(out->data + out->len, (size_t)need + 1, fmt, ap);
    va_end(ap);
    out->len += (size_t)need;
}

/* ----------------------------------------------------------- YAML subset */

typedef enum { Y_NULL, Y_SCALAR, Y_MAP, Y_SEQ } oc_ytype;

typedef struct oc_node {
    oc_ytype type;
    char *text;            /* Y_SCALAR */
    int count;
    char **keys;           /* Y_MAP */
    struct oc_node **items;
    int *key_line;         /* Y_MAP: line of each key (0-based) */
    int *end_line;         /* Y_MAP: last line of each entry */
} oc_node;

static oc_node *oc_new_node(oc_ytype type)
{
    oc_node *node = (oc_node *)oc_alloc(sizeof(oc_node));
    node->type = type;
    return node;
}

static void oc_add(oc_node *node, char *key, oc_node *item, int first, int last)
{
    int at = node->count++;
    node->items = (oc_node **)realloc(node->items, sizeof(oc_node *) * (size_t)node->count);
    node->keys = (char **)realloc(node->keys, sizeof(char *) * (size_t)node->count);
    node->key_line = (int *)realloc(node->key_line, sizeof(int) * (size_t)node->count);
    node->end_line = (int *)realloc(node->end_line, sizeof(int) * (size_t)node->count);
    if (node->items == NULL || node->keys == NULL || node->key_line == NULL || node->end_line == NULL) {
        oc_die("out of memory");
    }
    node->items[at] = item;
    node->keys[at] = key;
    node->key_line[at] = first;
    node->end_line[at] = last;
}

static oc_node *oc_get(const oc_node *node, const char *key)
{
    int idx;
    if (node == NULL || node->type != Y_MAP) {
        return NULL;
    }
    for (idx = 0; idx < node->count; idx++) {
        if (strcmp(node->keys[idx], key) == 0) {
            return node->items[idx];
        }
    }
    return NULL;
}

static int oc_index_of(const oc_node *node, const char *key)
{
    int idx;
    if (node == NULL || node->type != Y_MAP) {
        return -1;
    }
    for (idx = 0; idx < node->count; idx++) {
        if (strcmp(node->keys[idx], key) == 0) {
            return idx;
        }
    }
    return -1;
}

typedef struct {
    const char *pos;
    int line;
} oc_flow;

static void oc_skip_space(oc_flow *flow)
{
    while (*flow->pos == ' ' || *flow->pos == '\t') {
        flow->pos++;
    }
}

static oc_node *oc_parse_flow(oc_flow *flow);

/* One escape of a double-quoted scalar after its backslash: \n \t \r \0 \xHH
 * \uXXXX (as UTF-8) or the character itself.  Returns what follows it. */
static const char *oc_unescape(const char *pos, oc_text *out)
{
    char *end = NULL;
    unsigned long code;
    char digits[5];
    switch (*pos) {
    case 'n': oc_put(out, "\n"); return pos + 1;
    case 't': oc_put(out, "\t"); return pos + 1;
    case 'r': oc_put(out, "\r"); return pos + 1;
    case 'x':
        memcpy(digits, pos + 1, 2);
        digits[2] = '\0';
        code = strtoul(digits, &end, 16);
        if (end != digits + 2) {
            oc_die("bad \\x escape");
        }
        oc_put(out, "%c", (char)code);
        return pos + 3;
    case 'u':
        memcpy(digits, pos + 1, 4);
        digits[4] = '\0';
        code = strtoul(digits, &end, 16);
        if (end != digits + 4) {
            oc_die("bad \\u escape");
        }
        if (code < 0x80) {
            oc_put(out, "%c", (char)code);
        } else if (code < 0x800) {
            oc_put(out, "%c%c", (char)(0xC0 | (code >> 6)), (char)(0x80 | (code & 0x3F)));
        } else {
            oc_put(out, "%c%c%c", (char)(0xE0 | (code >> 12)), (char)(0x80 | ((code >> 6) & 0x3F)), (char)(0x80 | (code & 0x3F)));
        }
        return pos + 5;
    default:
        oc_put(out, "%c", *pos);
        return pos + 1;
    }
}

static oc_node *oc_parse_plain(oc_flow *flow)
{
    const char *start;
    const char *end;
    oc_node *node;
    oc_skip_space(flow);
    if (*flow->pos == '"') {
        oc_text value = { NULL, 0, 0 };
        flow->pos++;
        while (*flow->pos != '\0' && *flow->pos != '"') {
            if (*flow->pos == '\\' && flow->pos[1] != '\0') {
                flow->pos = oc_unescape(flow->pos + 1, &value);
                continue;
            }
            oc_put(&value, "%c", *flow->pos);
            flow->pos++;
        }
        if (*flow->pos != '"') {
            oc_die("line %d: unterminated string", flow->line + 1);
        }
        flow->pos++;
        node = oc_new_node(Y_SCALAR);
        node->text = value.data != NULL ? value.data : oc_strndup("", 0);
        return node;
    }
    start = flow->pos;
    while (*flow->pos != '\0' && *flow->pos != ',' && *flow->pos != ']' && *flow->pos != '}') {
        flow->pos++;
    }
    end = flow->pos;
    while (end > start && (end[-1] == ' ' || end[-1] == '\t')) {
        end--;
    }
    if (end - start == 4 && strncmp(start, "null", 4) == 0) {
        return oc_new_node(Y_NULL);
    }
    node = oc_new_node(Y_SCALAR);
    node->text = oc_strndup(start, (size_t)(end - start));
    return node;
}

static oc_node *oc_parse_flow(oc_flow *flow)
{
    oc_node *node;
    oc_skip_space(flow);
    if (*flow->pos == '[') {
        node = oc_new_node(Y_SEQ);
        flow->pos++;
        oc_skip_space(flow);
        if (*flow->pos == ']') {
            flow->pos++;
            return node;
        }
        for (;;) {
            oc_add(node, NULL, oc_parse_flow(flow), flow->line, flow->line);
            oc_skip_space(flow);
            if (*flow->pos == ',') {
                flow->pos++;
                continue;
            }
            if (*flow->pos == ']') {
                flow->pos++;
                return node;
            }
            oc_die("line %d: expected , or ] in a flow sequence", flow->line + 1);
        }
    }
    if (*flow->pos == '{') {
        node = oc_new_node(Y_MAP);
        flow->pos++;
        oc_skip_space(flow);
        if (*flow->pos == '}') {
            flow->pos++;
            return node;
        }
        for (;;) {
            const char *start;
            char *key;
            oc_skip_space(flow);
            start = flow->pos;
            while (*flow->pos != '\0' && !(flow->pos[0] == ':' && (flow->pos[1] == ' ' || flow->pos[1] == '\0'))) {
                flow->pos++;
            }
            if (*flow->pos != ':') {
                oc_die("line %d: expected : in a flow mapping", flow->line + 1);
            }
            key = oc_strndup(start, (size_t)(flow->pos - start));
            while (strlen(key) > 0 && key[strlen(key) - 1] == ' ') {
                key[strlen(key) - 1] = '\0';
            }
            flow->pos++;
            oc_add(node, key, oc_parse_flow(flow), flow->line, flow->line);
            oc_skip_space(flow);
            if (*flow->pos == ',') {
                flow->pos++;
                continue;
            }
            if (*flow->pos == '}') {
                flow->pos++;
                return node;
            }
            oc_die("line %d: expected , or } in a flow mapping", flow->line + 1);
        }
    }
    return oc_parse_plain(flow);
}

typedef struct {
    char **lines;   /* original lines, without the newline */
    char **clean;   /* without comments and trailing blanks */
    int count;
} oc_doc;

static int oc_indent(const char *line)
{
    int width = 0;
    while (line[width] == ' ') {
        width++;
    }
    return width;
}

static char *oc_strip_comment(const char *line)
{
    char *copy = oc_strndup(line, strlen(line));
    int quoted = 0;
    size_t idx;
    size_t len;
    for (idx = 0; copy[idx] != '\0'; idx++) {
        if (quoted && copy[idx] == '\\' && copy[idx + 1] != '\0') {
            idx++;
        } else if (copy[idx] == '"') {
            quoted = !quoted;
        } else if (copy[idx] == '#' && !quoted && (idx == 0 || copy[idx - 1] == ' ')) {
            copy[idx] = '\0';
            break;
        }
    }
    len = strlen(copy);
    while (len > 0 && (copy[len - 1] == ' ' || copy[len - 1] == '\t' || copy[len - 1] == '\r')) {
        copy[--len] = '\0';
    }
    return copy;
}

static int oc_next_line(const oc_doc *doc, int from)
{
    while (from < doc->count && doc->clean[from][0] == '\0') {
        from++;
    }
    return from;
}

static oc_node *oc_parse_block(const oc_doc *doc, int *at, int indent, int *last);

/* The value of `key:` whose rest of line is empty: a deeper block, or null. */
/* The colon that ends a mapping key: one followed by a space or the end of
 * the line, so that keys such as "meter::clamp" keep their colons. */
static const char *oc_key_colon(const char *text)
{
    const char *at = text;
    while ((at = strchr(at, ':')) != NULL) {
        if (at[1] == ' ' || at[1] == '\0') {
            return at;
        }
        at++;
    }
    return NULL;
}

static oc_node *oc_parse_nested(const oc_doc *doc, int *at, int indent, int *last)
{
    int next = oc_next_line(doc, *at);
    if (next < doc->count && oc_indent(doc->clean[next]) > indent) {
        *at = next;
        return oc_parse_block(doc, at, oc_indent(doc->clean[next]), last);
    }
    return oc_new_node(Y_NULL);
}

static oc_node *oc_parse_block(const oc_doc *doc, int *at, int indent, int *last)
{
    int line = oc_next_line(doc, *at);
    const char *text;
    oc_node *node;
    if (line >= doc->count) {
        *at = line;
        return oc_new_node(Y_NULL);
    }
    text = doc->clean[line] + indent;
    node = oc_new_node(text[0] == '-' && (text[1] == ' ' || text[1] == '\0') ? Y_SEQ : Y_MAP);
    while (line < doc->count && oc_indent(doc->clean[line]) == indent) {
        oc_flow flow;
        int end = line;
        text = doc->clean[line] + indent;
        flow.line = line;
        if (node->type == Y_SEQ) {
            if (text[0] != '-') {
                break;
            }
            flow.pos = text + 1;
            oc_add(node, NULL, oc_parse_flow(&flow), line, line);
            *last = line;
            line = oc_next_line(doc, line + 1);
            continue;
        } else {
            const char *colon = oc_key_colon(text);
            char *key;
            oc_node *value;
            int after;
            if (colon == NULL) {
                oc_die("line %d: expected key: value", line + 1);
            }
            key = oc_strndup(text, (size_t)(colon - text));
            flow.pos = colon + 1;
            oc_skip_space(&flow);
            after = line + 1;
            if (*flow.pos == '\0') {
                value = oc_parse_nested(doc, &after, indent, &end);
            } else {
                value = oc_parse_flow(&flow);
            }
            oc_add(node, key, value, line, end);
            *last = end;
            line = oc_next_line(doc, end + 1 > after ? end + 1 : after);
        }
    }
    *at = line;
    return node;
}

static oc_doc oc_read_doc(const char *file)
{
    oc_doc doc = { NULL, NULL, 0 };
    FILE *in = fopen(file, "rb");
    oc_text all = { NULL, 0, 0 };
    char chunk[4096];
    size_t got;
    char *cur;
    if (in == NULL) {
        oc_die("cannot read %s", file);
    }
    while ((got = fread(chunk, 1, sizeof(chunk), in)) > 0) {
        oc_put(&all, "%.*s", (int)got, chunk);
    }
    fclose(in);
    if (all.data == NULL) {
        return doc;
    }
    cur = all.data;
    while (*cur != '\0') {
        char *nl = strchr(cur, '\n');
        size_t len = nl != NULL ? (size_t)(nl - cur) : strlen(cur);
        doc.lines = (char **)realloc(doc.lines, sizeof(char *) * (size_t)(doc.count + 1));
        doc.clean = (char **)realloc(doc.clean, sizeof(char *) * (size_t)(doc.count + 1));
        if (doc.lines == NULL || doc.clean == NULL) {
            oc_die("out of memory");
        }
        doc.lines[doc.count] = oc_strndup(cur, len);
        doc.clean[doc.count] = oc_strip_comment(doc.lines[doc.count]);
        doc.count++;
        if (nl == NULL) {
            break;
        }
        cur = nl + 1;
    }
    return doc;
}

/* ------------------------------------------------------------- the axes */

/* The return values of a stub for its first, second, ... call; the last one
 * holds for every later call. */
typedef struct oc_sequence {
    int count;
    long long values[OC_MAX_CALLS];
} oc_sequence;

typedef struct {
    const char *name;     /* parameter or stub */
    int param;            /* index in the adapter's arguments, -1 for a stub */
    oc_stub *stub;
    oc_kind kind;
    int width;
    const oc_symbol *symbols;
    int count;
    long long values[OC_MAX_VALUES];
    oc_buffer *buffers;   /* OC_BUFFER */
    char **texts;         /* OC_STRING: values are indices, a null entry is NULL */
    struct oc_sequence *sequences; /* `sequence` (a stub): values are indices */
    int random[OC_MAX_VALUES];
    int neutral;
} oc_axis;

static int oc_symbol_value(const oc_symbol *symbols, const char *name, long long *value)
{
    if (symbols == NULL) {
        return 0;
    }
    for (; symbols->name != NULL; symbols++) {
        if (strcmp(symbols->name, name) == 0) {
            *value = symbols->value;
            return 1;
        }
    }
    return 0;
}

static const char *oc_symbol_name(const oc_symbol *symbols, long long value)
{
    if (symbols == NULL) {
        return NULL;
    }
    for (; symbols->name != NULL; symbols++) {
        if (symbols->value == value) {
            return symbols->name;
        }
    }
    return NULL;
}

/* A scalar of the suite as a value: a number (decimal or 0x hex, unsigned up to
 * 2^64-1) or, for enums, an enumerator name. */
static long long oc_scalar(const oc_node *node, const oc_symbol *symbols, const char *where)
{
    char *end = NULL;
    long long value = 0;
    if (node == NULL || node->type != Y_SCALAR) {
        oc_die("%s: expected a number", where);
    }
    if (oc_symbol_value(symbols, node->text, &value)) {
        return value;
    }
    if (node->text[0] == '-') {
        value = strtoll(node->text, &end, 0);
    } else {
        value = (long long)strtoull(node->text, &end, 0);
    }
    if (end == node->text || *end != '\0') {
        oc_die("%s: '%s' is not a number or a known name", where, node->text);
    }
    return value;
}

void *oc_seed_bytes(void)
{
    static long double bytes[16];
    memset(bytes, 0, sizeof(bytes));
    return bytes;
}

long long oc_bits(double value)
{
    long long bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

double oc_real(long long bits)
{
    double value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

/* A double rounded to a floating type of `width` bits (32: float). */
static double oc_round_real(double value, int width)
{
    if (width == 32) {
        return (double)(float)value;
    }
    return value;
}

/* The next value of a float (width 32) or double after `value` towards +inf
 * (direction 1) or -inf (-1), without libm. */
static double oc_step_real(double value, int width, int direction)
{
    if (isnan(value) || (isinf(value) && (value > 0) == (direction > 0))) {
        return value;
    }
    if (width == 32) {
        float narrow = (float)value;
        unsigned int bits;
        memcpy(&bits, &narrow, sizeof(bits));
        if (narrow == 0.0f) {
            bits = direction > 0 ? 1U : 0x80000001U;
        } else if ((narrow > 0.0f) == (direction > 0)) {
            bits++;
        } else {
            bits--;
        }
        memcpy(&narrow, &bits, sizeof(bits));
        return (double)narrow;
    } else {
        unsigned long long bits;
        memcpy(&bits, &value, sizeof(bits));
        if (value == 0.0) {
            bits = direction > 0 ? 1ULL : 0x8000000000000001ULL;
        } else if ((value > 0.0) == (direction > 0)) {
            bits++;
        } else {
            bits--;
        }
        memcpy(&value, &bits, sizeof(bits));
        return value;
    }
}

/* A floating scalar of the suite: a number, nan, inf, -inf, or (for the
 * limits) min, max, -max, tiny (the smallest normal number). */
static double oc_real_scalar(const oc_node *node, int width, const char *where)
{
    const char *text;
    char *end = NULL;
    double value;
    if (node == NULL || node->type != Y_SCALAR) {
        oc_die("%s: expected a number", where);
    }
    text = node->text;
    if (strcmp(text, "nan") == 0) {
        return NAN;
    }
    if (strcmp(text, "inf") == 0) {
        return INFINITY;
    }
    if (strcmp(text, "-inf") == 0) {
        return -INFINITY;
    }
    if (strcmp(text, "max") == 0 || strcmp(text, "-max") == 0) {
        value = width == 32 ? 3.40282346638528859812e+38 : 1.79769313486231570815e+308;
        return text[0] == '-' ? -value : value;
    }
    if (strcmp(text, "tiny") == 0) {
        return width == 32 ? 1.17549435082228750797e-38 : 2.22507385850720138309e-308;
    }
    value = strtod(text, &end);
    if (end != text && (*end == '+' || *end == '-') && end[1] == '\0') {
        /* "c+", "c-": the next representable value above or below c */
        return oc_step_real(oc_round_real(value, width), width, *end == '+' ? 1 : -1);
    }
    if (end == text || *end != '\0') {
        oc_die("%s: '%s' is not a floating point number", where, text);
    }
    return oc_round_real(value, width);
}

/* Text of a double that reads back to the same value: %.9g for float, %.17g
 * for double; nan, inf, -inf. */
static void oc_real_text(char *buf, size_t size, double value, int width)
{
    if (isnan(value)) {
        snprintf(buf, size, "nan");
    } else if (isinf(value)) {
        snprintf(buf, size, value < 0 ? "-inf" : "inf");
    } else if (value == 0.0 && signbit(value)) {
        snprintf(buf, size, "-0.0");
    } else {
        snprintf(buf, size, width == 32 ? "%.9g" : "%.17g", value);
        if (strchr(buf, '.') == NULL && strchr(buf, 'e') == NULL && strchr(buf, 'n') == NULL) {
            size_t len = strlen(buf);
            if (len + 2 < size) {
                memcpy(buf + len, ".0", 3);
            }
        }
    }
}

static void oc_limits(oc_kind kind, int width, unsigned long long *span, long long *low)
{
    if (kind == OC_BOOL) {
        *low = 0;
        *span = 2;
        return;
    }
    if (width >= 64) {
        *low = kind == OC_INT ? (long long)(1ULL << 63) : 0;
        *span = 0; /* the whole 2^64 */
        return;
    }
    *span = 1ULL << width;
    *low = kind == OC_INT ? -(long long)(1ULL << (width - 1)) : 0;
}

static unsigned long long oc_splitmix(unsigned long long *state)
{
    unsigned long long value = (*state += 0x9E3779B97F4A7C15ULL);
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31);
}

static int oc_axis_has(const oc_axis *axis, long long value)
{
    int idx;
    for (idx = 0; idx < axis->count; idx++) {
        if (axis->values[idx] == value) {
            return 1;
        }
    }
    return 0;
}

static void oc_axis_push(oc_axis *axis, long long value, int random)
{
    if (oc_axis_has(axis, value)) {
        return;
    }
    if (axis->count >= OC_MAX_VALUES) {
        oc_die("axis %s: more than %d values", axis->name, OC_MAX_VALUES);
    }
    axis->random[axis->count] = random;
    axis->values[axis->count++] = value;
}

static void oc_axis_list(oc_axis *axis, const oc_node *list, const char *what)
{
    int idx;
    if (list == NULL) {
        return;
    }
    if (list->type != Y_SEQ) {
        oc_die("axis %s: %s must be a list", axis->name, what);
    }
    for (idx = 0; idx < list->count; idx++) {
        if (axis->kind == OC_FLOAT) {
            oc_axis_push(axis, oc_bits(oc_real_scalar(list->items[idx], axis->width, axis->name)), 0);
        } else {
            oc_axis_push(axis, oc_scalar(list->items[idx], axis->symbols, axis->name), 0);
        }
    }
}

/* `strings: [null, "", "a", ...]`: the values are the indices of the texts. */
static void oc_axis_strings(oc_axis *axis, const oc_node *list)
{
    int idx;
    if (list == NULL || list->type != Y_SEQ || list->count == 0 || list->count > OC_MAX_VALUES) {
        oc_die("axis %s: a string axis needs `strings`, a list of null or quoted strings", axis->name);
    }
    axis->texts = (char **)oc_alloc(sizeof(char *) * (size_t)list->count);
    for (idx = 0; idx < list->count; idx++) {
        const oc_node *one = list->items[idx];
        if (one->type == Y_SCALAR) {
            axis->texts[idx] = one->text;
        } else if (one->type != Y_NULL) {
            oc_die("axis %s: a string is null or a quoted string", axis->name);
        }
        axis->values[idx] = idx;
        axis->random[idx] = 0;
    }
    axis->count = list->count;
    axis->neutral = 0;
    for (idx = 0; idx < axis->count; idx++) {
        if (axis->texts[idx] != NULL && axis->texts[idx][0] != '\0') {
            axis->neutral = idx;
            break;
        }
    }
}

/* `pointer: [object, null]`: 0 the object, 1 a null pointer. */
static void oc_axis_pointer(oc_axis *axis, const oc_node *list)
{
    int idx;
    if (list == NULL || list->type != Y_SEQ || list->count == 0) {
        oc_die("axis %s: a pointer axis needs `pointer`, a list of object and null", axis->name);
    }
    for (idx = 0; idx < list->count; idx++) {
        const oc_node *one = list->items[idx];
        if (one->type == Y_NULL) {
            oc_axis_push(axis, 1, 0);
        } else if (one->type == Y_SCALAR && strcmp(one->text, "object") == 0) {
            oc_axis_push(axis, 0, 0);
        } else {
            oc_die("axis %s: pointer values are object and null", axis->name);
        }
    }
    axis->neutral = 0;
}

/* A random double of a wide spread of magnitudes: sign, mantissa in [0, 1),
 * scale 10^0 .. 10^9; rounded to the axis' width. */
static double oc_random_real(unsigned long long *state, int width)
{
    unsigned long long raw = oc_splitmix(state);
    double unit = (double)(raw >> 11) / 9007199254740992.0;
    int scale = (int)(oc_splitmix(state) % 10ULL);
    double value = unit;
    while (scale-- > 0) {
        value *= 10.0;
    }
    if (raw & 1ULL) {
        value = -value;
    }
    return oc_round_real(value, width);
}

static void oc_buffer_of(const oc_node *node, oc_buffer *buf, const char *name)
{
    int idx;
    memset(buf, 0, sizeof(*buf));
    if (node->type == Y_NULL) {
        buf->is_null = 1;
        return;
    }
    if (node->type != Y_SEQ || node->count > OC_MAX_ITEMS) {
        oc_die("axis %s: a buffer is null or a list of at most %d numbers", name, OC_MAX_ITEMS);
    }
    buf->count = node->count;
    for (idx = 0; idx < node->count; idx++) {
        buf->items[idx] = oc_scalar(node->items[idx], NULL, name);
    }
}

/* Builds an axis from its suite entry: bounds, branches, enum, random, buffers. */
/* A value of a stub's return as the suite writes it. */
static long long oc_return_value(const oc_axis *axis, const oc_node *node)
{
    if (axis->kind == OC_FLOAT) {
        return oc_bits(oc_real_scalar(node, axis->width, axis->name));
    }
    return oc_scalar(node, axis->symbols, axis->name);
}

/* `sequence: [[100, -1], [4095]]`: each value of the axis is the list of
 * return values of the stub's calls in one cell (a scalar: a list of one). */
static void oc_axis_sequences(oc_axis *axis, const oc_node *list)
{
    int idx;
    if (axis->param >= 0) {
        oc_die("axis %s: only a stub can have a `sequence`", axis->name);
    }
    if (list->type != Y_SEQ || list->count == 0) {
        oc_die("axis %s: `sequence` needs a list of lists", axis->name);
    }
    axis->sequences = (oc_sequence *)oc_alloc(sizeof(oc_sequence) * (size_t)list->count);
    for (idx = 0; idx < list->count && idx < OC_MAX_VALUES; idx++) {
        const oc_node *item = list->items[idx];
        oc_sequence *seq = &axis->sequences[idx];
        if (item->type == Y_SEQ) {
            int call;
            if (item->count == 0) {
                oc_die("axis %s: an empty sequence", axis->name);
            }
            for (call = 0; call < item->count && call < OC_MAX_CALLS; call++) {
                seq->values[call] = oc_return_value(axis, item->items[call]);
            }
            seq->count = call;
        } else {
            seq->values[0] = oc_return_value(axis, item);
            seq->count = 1;
        }
        axis->values[idx] = idx;
        axis->random[idx] = 0;
    }
    axis->count = idx;
    axis->neutral = 0;
}

static void oc_axis_build(oc_axis *axis, const oc_node *spec)
{
    const oc_node *random = oc_get(spec, "random");
    const oc_node *buffers = oc_get(spec, "buffers");
    int idx;
    if (spec == NULL || spec->type != Y_MAP) {
        oc_die("axis %s: expected a mapping", axis->name);
    }
    if (oc_get(spec, "sequence") != NULL) {
        oc_axis_sequences(axis, oc_get(spec, "sequence"));
        return;
    }
    if (axis->kind == OC_STRING) {
        oc_axis_strings(axis, oc_get(spec, "strings"));
        return;
    }
    if (axis->kind == OC_POINTER) {
        oc_axis_pointer(axis, oc_get(spec, "pointer"));
        return;
    }
    if (axis->kind == OC_BUFFER) {
        if (buffers == NULL || buffers->type != Y_SEQ || buffers->count == 0) {
            oc_die("axis %s: a buffer axis needs `buffers`", axis->name);
        }
        axis->buffers = (oc_buffer *)oc_alloc(sizeof(oc_buffer) * (size_t)buffers->count);
        for (idx = 0; idx < buffers->count && idx < OC_MAX_VALUES; idx++) {
            oc_buffer_of(buffers->items[idx], &axis->buffers[idx], axis->name);
            axis->values[idx] = idx;
            axis->random[idx] = 0;
        }
        axis->count = idx;
        axis->neutral = 0;
        for (idx = 0; idx < axis->count; idx++) {
            if (!axis->buffers[idx].is_null && axis->buffers[idx].count > 0) {
                axis->neutral = idx;
                break;
            }
        }
        return;
    }
    oc_axis_list(axis, oc_get(spec, "bounds"), "bounds");
    oc_axis_list(axis, oc_get(spec, "branches"), "branches");
    oc_axis_list(axis, oc_get(spec, "enum"), "enum");
    oc_axis_list(axis, oc_get(spec, "values"), "values");
    if (random != NULL) {
        const oc_node *count_node = oc_get(random, "count");
        const oc_node *seed_node = oc_get(random, "seed");
        long long count = count_node != NULL ? oc_scalar(count_node, NULL, axis->name) : 0;
        unsigned long long state = seed_node != NULL ? (unsigned long long)oc_scalar(seed_node, NULL, axis->name) : 0;
        unsigned long long span;
        long long low;
        long long made = 0;
        int tries = 0;
        oc_limits(axis->kind, axis->width, &span, &low);
        while (made < count && tries < 100000) {
            unsigned long long raw = axis->kind == OC_FLOAT ? 0ULL : oc_splitmix(&state);
            long long value = span == 0 ? (long long)raw : (long long)((unsigned long long)low + raw % span);
            if (axis->kind == OC_FLOAT) {
                value = oc_bits(oc_random_real(&state, axis->width));
            }
            tries++;
            if (!oc_axis_has(axis, value)) {
                oc_axis_push(axis, value, 1);
                made++;
            }
        }
    }
    if (axis->count == 0) {
        oc_die("axis %s: no values", axis->name);
    }
    axis->neutral = 0;
    for (idx = 0; idx < axis->count; idx++) {
        if (axis->values[idx] == 0) {
            axis->neutral = idx;
            break;
        }
    }
    if (axis->kind == OC_ENUM) {
        axis->neutral = 0;
    }
}

/* ------------------------------------------------------------ the cells */

typedef struct {
    int count;
    int capacity;
    int rank;
    int *index; /* count * rank */
} oc_cells;

static int oc_cell_equal(const int *one, const int *two, int rank)
{
    int idx;
    for (idx = 0; idx < rank; idx++) {
        if (one[idx] != two[idx]) {
            return 0;
        }
    }
    return 1;
}

static void oc_cells_add(oc_cells *cells, const int *cell)
{
    int idx;
    for (idx = 0; idx < cells->count; idx++) {
        if (oc_cell_equal(cells->index + idx * cells->rank, cell, cells->rank)) {
            return;
        }
    }
    if (cells->count >= OC_MAX_CELLS) {
        oc_die("more than %d cells", OC_MAX_CELLS);
    }
    if (cells->count >= cells->capacity) {
        cells->capacity = cells->capacity == 0 ? 64 : cells->capacity * 2;
        cells->index = (int *)realloc(cells->index, sizeof(int) * (size_t)cells->capacity * (size_t)(cells->rank > 0 ? cells->rank : 1));
        if (cells->index == NULL) {
            oc_die("out of memory");
        }
    }
    memcpy(cells->index + cells->count * cells->rank, cell, sizeof(int) * (size_t)cells->rank);
    cells->count++;
}

/* The value an axis takes in the `turn`-th cell of `each` beside another
 * axis' value: its neutral value, or with `rotate` its non-random values in
 * turn, so that random values meet different values of the other axes. */
static int oc_beside(const oc_axis *axis, int turn, int rotate)
{
    int fixed = 0;
    int idx;
    if (!rotate) {
        return axis->neutral;
    }
    for (idx = 0; idx < axis->count; idx++) {
        fixed += !axis->random[idx];
    }
    if (fixed == 0) {
        return axis->neutral;
    }
    turn %= fixed;
    for (idx = 0; idx < axis->count; idx++) {
        if (!axis->random[idx] && turn-- == 0) {
            return idx;
        }
    }
    return axis->neutral;
}

/* Every value of every axis at least once; the other axes beside it as
 * oc_beside says. */
static void oc_combine_each(oc_cells *cells, const oc_axis *axes, int rank, int rotate)
{
    int cell[OC_MAX_AXES];
    int axis;
    int value;
    int turn = 0;
    for (axis = 0; axis < rank; axis++) {
        cell[axis] = axes[axis].neutral;
    }
    oc_cells_add(cells, cell);
    for (axis = 0; axis < rank; axis++) {
        for (value = 0; value < axes[axis].count; value++) {
            int other;
            for (other = 0; other < rank; other++) {
                cell[other] = oc_beside(&axes[other], turn, rotate);
            }
            cell[axis] = value;
            oc_cells_add(cells, cell);
            turn++;
        }
    }
}

static void oc_combine_full(oc_cells *cells, const oc_axis *axes, int rank)
{
    int cell[OC_MAX_AXES];
    int axis;
    for (axis = 0; axis < rank; axis++) {
        cell[axis] = 0;
    }
    if (rank == 0) {
        oc_cells_add(cells, cell);
        return;
    }
    for (;;) {
        oc_cells_add(cells, cell);
        for (axis = rank - 1; axis >= 0; axis--) {
            if (++cell[axis] < axes[axis].count) {
                break;
            }
            cell[axis] = 0;
        }
        if (axis < 0) {
            return;
        }
    }
}

/* Every pair of values of two axes, random values left out, in few cells:
 * each uncovered pair starts a cell, the other axes take the value that covers
 * the most uncovered pairs with the axes set so far (ties: the lower index).
 * Then `each` adds the values not seen yet (the random ones). */
static void oc_combine_pairwise(oc_cells *cells, const oc_axis *axes, int rank)
{
    int first;
    int second;
    unsigned char *covered;
    size_t stride = OC_MAX_VALUES;
    size_t size = (size_t)rank * (size_t)rank * stride * stride;
    if (rank < 2) {
        oc_combine_each(cells, axes, rank, 0);
        return;
    }
    covered = (unsigned char *)oc_alloc(size);
#define OC_PAIR(a, va, b, vb) covered[(((size_t)(a) * (size_t)rank + (size_t)(b)) * stride + (size_t)(va)) * stride + (size_t)(vb)]
    for (first = 0; first < rank; first++) {
        for (second = first + 1; second < rank; second++) {
            int va;
            int vb;
            for (va = 0; va < axes[first].count; va++) {
                for (vb = 0; vb < axes[second].count; vb++) {
                    int cell[OC_MAX_AXES];
                    int set[OC_MAX_AXES];
                    int axis;
                    if (axes[first].random[va] || axes[second].random[vb] || OC_PAIR(first, va, second, vb)) {
                        continue;
                    }
                    for (axis = 0; axis < rank; axis++) {
                        set[axis] = 0;
                        cell[axis] = axes[axis].neutral;
                    }
                    cell[first] = va;
                    cell[second] = vb;
                    set[first] = 1;
                    set[second] = 1;
                    for (axis = 0; axis < rank; axis++) {
                        int best = axes[axis].neutral;
                        int best_gain = -1;
                        int value;
                        if (set[axis]) {
                            continue;
                        }
                        for (value = 0; value < axes[axis].count; value++) {
                            int gain = 0;
                            int other;
                            if (axes[axis].random[value]) {
                                continue;
                            }
                            for (other = 0; other < rank; other++) {
                                if (!set[other]) {
                                    continue;
                                }
                                if (other < axis ? !OC_PAIR(other, cell[other], axis, value) : !OC_PAIR(axis, value, other, cell[other])) {
                                    gain++;
                                }
                            }
                            if (gain > best_gain) {
                                best_gain = gain;
                                best = value;
                            }
                        }
                        cell[axis] = best;
                        set[axis] = 1;
                    }
                    {
                        int one;
                        int two;
                        for (one = 0; one < rank; one++) {
                            for (two = one + 1; two < rank; two++) {
                                OC_PAIR(one, cell[one], two, cell[two]) = 1;
                            }
                        }
                    }
                    oc_cells_add(cells, cell);
                }
            }
        }
    }
#undef OC_PAIR
    free(covered);
    oc_combine_each(cells, axes, rank, 1);
}

static int oc_cell_random(const int *cell, const oc_axis *axes, int rank)
{
    int axis;
    for (axis = 0; axis < rank; axis++) {
        if (axes[axis].random[cell[axis]]) {
            return 1;
        }
    }
    return 0;
}

/* max_cases: cells with random values are dropped from the end first; cells of
 * bounds and branches never.  Returns the number dropped. */
static int oc_cap(oc_cells *cells, const oc_axis *axes, int rank, int max_cases)
{
    int dropped = 0;
    int idx;
    if (max_cases <= 0) {
        return 0;
    }
    for (idx = cells->count - 1; idx >= 0 && cells->count > max_cases; idx--) {
        if (oc_cell_random(cells->index + idx * rank, axes, rank)) {
            memmove(cells->index + idx * rank, cells->index + (idx + 1) * rank, sizeof(int) * (size_t)((cells->count - idx - 1) * rank));
            cells->count--;
            dropped++;
        }
    }
    return dropped;
}

static int oc_cells_rank;

static int oc_cell_order(const void *one, const void *two)
{
    const int *left = (const int *)one;
    const int *right = (const int *)two;
    int axis;
    for (axis = 0; axis < oc_cells_rank; axis++) {
        if (left[axis] != right[axis]) {
            return left[axis] < right[axis] ? -1 : 1;
        }
    }
    return 0;
}

/* Cells in index order: the sparse tensors read like a table, and a full grid
 * is row-major. */
static void oc_sort_cells(oc_cells *cells)
{
    if (cells->rank == 0 || cells->count < 2) {
        return;
    }
    oc_cells_rank = cells->rank;
    qsort(cells->index, (size_t)cells->count, sizeof(int) * (size_t)cells->rank, oc_cell_order);
}

/* ------------------------------------------------------------ running */

const oc_symbol oc_pointer_symbols[] = { { "object", 0 }, { "NULL", 1 }, { 0, 0 } };

/* Per stub (its index in oc_stubs): the arguments of its calls in the
 * current cell, and the return sequence of the cell (NULL: `value`). */
static long long oc_stub_seen[OC_MAX_STUBS][OC_MAX_CALLS][OC_MAX_STUB_ARGS];
static const oc_sequence *oc_stub_sequence[OC_MAX_STUBS];

static int oc_stub_index(const oc_stub *stub)
{
    int idx;
    for (idx = 0; idx < OC_MAX_STUBS && oc_stubs[idx] != NULL; idx++) {
        if (oc_stubs[idx] == stub) {
            return idx;
        }
    }
    return -1;
}

void oc_stub_arg(oc_stub *stub, int idx, long long value)
{
    int which = oc_stub_index(stub);
    if (which >= 0 && idx >= 0 && idx < OC_MAX_STUB_ARGS && stub->calls >= 0 && stub->calls < OC_MAX_CALLS) {
        oc_stub_seen[which][stub->calls][idx] = value;
    }
}

/* The value of the current call: from the cell's sequence, if it has one. */
static void oc_stub_next(oc_stub *stub)
{
    int which = oc_stub_index(stub);
    const oc_sequence *seq = which >= 0 ? oc_stub_sequence[which] : NULL;
    if (seq != NULL && seq->count > 0) {
        stub->value = seq->values[stub->calls < seq->count ? stub->calls : seq->count - 1];
    }
    stub->calls++;
}

long long oc_stub_enter(oc_stub *stub)
{
    oc_stub_next(stub);
    return stub->value;
}

double oc_stub_enter_real(oc_stub *stub)
{
    oc_stub_next(stub);
    return oc_real(stub->value);
}

typedef struct {
    int crashed;     /* signal number, or -1: no result */
    int exited;      /* the function called exit(): no outputs, exit_code */
    int exit_code;
    long long values[OC_MAX_OUTPUTS];
    char texts[OC_MAX_OUTPUTS][OC_MAX_TEXT_OUT];
    long calls[OC_MAX_STUBS];
    long long args[OC_MAX_STUBS][OC_MAX_CALLS][OC_MAX_STUB_ARGS];
    int mem_errors;  /* --memory: overflows, bad frees, writes after free */
    int mem_leaks;   /* --memory: blocks of the call not freed */
    long long mem_leaked;
    char mem_text[200];
} oc_observed;

/* The memory mode (oc_memrt.c): weak, so a binary without it still links. */
extern void oc_mem_start(int fail_at, const void *stack_top) __attribute__((weak));
extern void oc_mem_mark(int in_call, const void *caller_frame) __attribute__((weak));
extern void oc_mem_stop(int *errors, int *leaks, long long *leaked, char *text, size_t size) __attribute__((weak));
extern void oc_mem_own(const void *ptr) __attribute__((weak));
static int oc_memory;
static int oc_fail_alloc;

void oc_mem_keep(const void *ptr)
{
    if (oc_memory && oc_mem_own != NULL) {
        oc_mem_own(ptr);
    }
}

void oc_mem_call(int in_call)
{
    if (oc_memory && oc_mem_mark != NULL) {
        oc_mem_mark(in_call, __builtin_frame_address(0));
    }
}

/* `stack_top`: a local of the cell's frame, above the adapter's. */
static void oc_mem_begin(const void *stack_top)
{
    if (oc_memory) {
        oc_mem_start(oc_fail_alloc, stack_top);
    }
}

static void oc_mem_end(oc_observed *seen)
{
    if (oc_memory) {
        oc_mem_stop(&seen->mem_errors, &seen->mem_leaks, &seen->mem_leaked, seen->mem_text, sizeof(seen->mem_text));
    }
}

void oc_out_text(oc_out *out, int idx, const char *text)
{
    if (idx < 0 || idx >= OC_MAX_OUTPUTS) {
        return;
    }
    strncpy(out->texts[idx], text != NULL ? text : "", OC_MAX_TEXT_OUT - 1);
    out->texts[idx][OC_MAX_TEXT_OUT - 1] = '\0';
    out->values[idx] = text == NULL;
}

static int oc_stub_count(void)
{
    int count = 0;
    while (oc_stubs[count] != NULL) {
        count++;
    }
    return count;
}

static void oc_take(const oc_function *fn, const oc_out *out, int stubs, oc_observed *seen)
{
    int idx;
    for (idx = 0; idx < fn->output_count && idx < OC_MAX_OUTPUTS; idx++) {
        seen->values[idx] = out->values[idx];
        memcpy(seen->texts[idx], out->texts[idx], OC_MAX_TEXT_OUT);
    }
    for (idx = 0; idx < stubs && idx < OC_MAX_STUBS; idx++) {
        seen->calls[idx] = oc_stubs[idx]->calls;
    }
    memcpy(seen->args, oc_stub_seen, sizeof(seen->args));
}

/* Coverage of a cell that crashes: the counters of a forked cell are only
 * written at exit, so a crashing cell would lose every line it ran.  The
 * child writes them from the signal handler (when the binary is built with
 * clang's or gcc's coverage) and then dies of the same signal. */
extern int __llvm_profile_write_file(void) __attribute__((weak));
extern void __gcov_dump(void) __attribute__((weak));

static void oc_crash_handler(int sig)
{
    if (__llvm_profile_write_file != NULL) {
        (void)__llvm_profile_write_file();
    }
    if (__gcov_dump != NULL) {
        __gcov_dump();
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

static void oc_catch_crashes(void)
{
    static char alt_stack[1 << 16];
    static const int signals[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT, SIGALRM };
    stack_t stack;
    struct sigaction act;
    size_t idx;
    memset(&stack, 0, sizeof(stack));
    stack.ss_sp = alt_stack;
    stack.ss_size = sizeof(alt_stack);
    (void)sigaltstack(&stack, NULL);
    memset(&act, 0, sizeof(act));
    act.sa_handler = oc_crash_handler;
    act.sa_flags = SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&act.sa_mask);
    for (idx = 0; idx < sizeof(signals) / sizeof(signals[0]); idx++) {
        (void)sigaction(signals[idx], &act, NULL);
    }
}

/* After this many of the last 16 cells of one function timed out, its other
 * cells are not run (each would cost the 5 s alarm): they count as timed out.
 * `--hang-limit N` sets it, 0 runs every cell. */
static int oc_hang_limit = 8;

static void oc_run_cell(const oc_function *fn, const oc_arg *args, int use_fork, oc_observed *seen)
{
    int stubs = oc_stub_count();
    int idx;
    oc_out out;
    memset(seen, 0, sizeof(*seen));
    memset(&out, 0, sizeof(out));
    for (idx = 0; idx < stubs; idx++) {
        oc_stubs[idx]->calls = 0;
    }
    memset(oc_stub_seen, 0, sizeof(oc_stub_seen));
    if (use_fork) {
        int pipe_fd[2];
        pid_t child;
        int status = 0;
        if (pipe(pipe_fd) != 0) {
            oc_die("pipe failed");
        }
        fflush(NULL);
        child = fork();
        if (child < 0) {
            oc_die("fork failed");
        }
        if (child == 0) {
            oc_observed mine;
            close(pipe_fd[0]);
            oc_catch_crashes();
            alarm(5);
            memset(&mine, 0, sizeof(mine));
            oc_mem_begin(&mine);
            fn->run(args, &out);
            oc_mem_end(&mine);
            oc_take(fn, &out, stubs, &mine);
            if (write(pipe_fd[1], &mine, sizeof(mine)) != (ssize_t)sizeof(mine)) {
                exit(3);
            }
            close(pipe_fd[1]);
            exit(0); /* exit, not _exit: coverage counters are written at exit */
        }
        close(pipe_fd[1]);
        if (read(pipe_fd[0], seen, sizeof(*seen)) != (ssize_t)sizeof(*seen)) {
            memset(seen, 0, sizeof(*seen));
            seen->crashed = -1;
            waitpid(child, &status, 0);
            if (WIFEXITED(status)) {
                /* the function ended the process itself */
                seen->crashed = 0;
                seen->exited = 1;
                seen->exit_code = WEXITSTATUS(status);
            }
        } else {
            waitpid(child, &status, 0);
        }
        close(pipe_fd[0]);
        if (WIFSIGNALED(status)) {
            seen->crashed = WTERMSIG(status);
        }
        return;
    }
    oc_mem_begin(&out);
    fn->run(args, &out);
    oc_mem_end(seen);
    oc_take(fn, &out, stubs, seen);
}

/* ------------------------------------------------------- expectations */

/* The value of a tensor at `cell`: dense (nested lists) or sparse
 * (`- { at: [...], value: v }`).  NULL when the tensor has no such cell. */
static const oc_node *oc_tensor_node(const oc_node *tensor, const int *cell, int rank)
{
    int axis;
    if (tensor == NULL || tensor->type != Y_SEQ) {
        return NULL;
    }
    if (tensor->count > 0 && tensor->items[0]->type == Y_MAP) {
        int idx;
        for (idx = 0; idx < tensor->count; idx++) {
            const oc_node *at = oc_get(tensor->items[idx], "at");
            int same = at != NULL && at->type == Y_SEQ && at->count == rank;
            for (axis = 0; same && axis < rank; axis++) {
                same = at->items[axis]->type == Y_SCALAR && atoi(at->items[axis]->text) == cell[axis];
            }
            if (same) {
                return oc_get(tensor->items[idx], "value");
            }
        }
        return NULL;
    }
    for (axis = 0; axis < rank; axis++) {
        if (tensor == NULL || tensor->type != Y_SEQ || cell[axis] >= tensor->count) {
            return NULL;
        }
        tensor = tensor->items[cell[axis]];
    }
    if (rank == 0) {
        tensor = tensor->count > 0 ? tensor->items[0] : NULL; /* one cell: [v] */
    }
    return tensor;
}

static const oc_node *oc_tensor_at(const oc_node *tensor, const int *cell, int rank)
{
    tensor = oc_tensor_node(tensor, cell, rank);
    return tensor != NULL && tensor->type == Y_SCALAR ? tensor : NULL;
}

/* The value an output of `kind` and `width` bits really has (the adapter
 * widens it to long long). */
static long long oc_normal(long long value, oc_kind kind, int width)
{
    if (kind == OC_UINT && width < 64) {
        return (long long)((unsigned long long)value & ((1ULL << width) - 1ULL));
    }
    if (kind == OC_BOOL) {
        return value != 0;
    }
    return value;
}

static void oc_value_text(char *buf, size_t size, long long value, oc_kind kind, int width, const oc_symbol *symbols)
{
    const char *name = oc_symbol_name(symbols, value);
    if (kind == OC_FLOAT) {
        oc_real_text(buf, size, oc_real(value), width);
    } else if ((kind == OC_ENUM || kind == OC_POINTER) && name != NULL) {
        snprintf(buf, size, "%s", name);
    } else if (kind == OC_UINT) {
        snprintf(buf, size, "%llu", (unsigned long long)oc_normal(value, kind, width));
    } else {
        snprintf(buf, size, "%lld", oc_normal(value, kind, width));
    }
}

/* Output `idx` of a cell as the suite writes it: a string quoted, with escapes
 * for the quote, the backslash and control characters. */
static void oc_seen_text(char *buf, size_t size, const oc_observed *seen, int idx, const oc_output *one)
{
    const unsigned char *pos;
    size_t used = 0;
    if (one->kind != OC_STRING) {
        oc_value_text(buf, size, seen->values[idx], one->kind, one->width, one->symbols);
        return;
    }
    if (seen->values[idx]) {
        snprintf(buf, size, "null");
        return;
    }
    buf[used++] = '"';
    for (pos = (const unsigned char *)seen->texts[idx]; *pos != '\0' && used + 6 < size; pos++) {
        if (*pos == '"' || *pos == '\\') {
            buf[used++] = '\\';
            buf[used++] = (char)*pos;
        } else if (*pos < 0x20) {
            used += (size_t)snprintf(buf + used, size - used, "\\x%02x", *pos);
        } else {
            buf[used++] = (char)*pos;
        }
    }
    buf[used++] = '"';
    buf[used] = '\0';
}

/* An expected value of the suite against an observed output.  Floating point
 * compares exactly (nan equals nan), or within `tolerance` when it is > 0. */
static int oc_value_matches(const oc_node *want, long long seen, const oc_output *out, double tolerance, const char *where)
{
    if (out->kind == OC_FLOAT) {
        double expected = oc_real_scalar(want, out->width, where);
        double actual = oc_real(seen);
        if (isnan(expected) || isnan(actual)) {
            return isnan(expected) && isnan(actual);
        }
        if (tolerance > 0.0) {
            return fabs(expected - actual) <= tolerance;
        }
        return expected == actual && signbit(expected) == signbit(actual);
    }
    return oc_normal(oc_scalar(want, out->symbols, where), out->kind, out->width) == oc_normal(seen, out->kind, out->width);
}

static int oc_matches(const oc_node *want, const oc_observed *seen_cell, int idx, const oc_output *out, double tolerance, const char *where)
{
    long long seen = seen_cell->values[idx];
    if (out->kind == OC_STRING) {
        if (want->type == Y_NULL || seen) {
            return want->type == Y_NULL && seen;
        }
        return want->type == Y_SCALAR && strcmp(want->text, seen_cell->texts[idx]) == 0;
    }
    return oc_value_matches(want, seen, out, tolerance, where);
}

/* The recorded values of argument `arg` of stub `which` as a flow list, one
 * item per call. */
static void oc_args_text(char *buf, size_t size, const oc_observed *seen, int which, int arg)
{
    const oc_output *one = &oc_stubs[which]->args[arg];
    long calls = seen->calls[which] < OC_MAX_CALLS ? seen->calls[which] : OC_MAX_CALLS;
    long call;
    size_t used = 0;
    used += (size_t)snprintf(buf, size, "[");
    for (call = 0; call < calls && used + 2 < size; call++) {
        char value[64];
        oc_value_text(value, sizeof(value), seen->args[which][call][arg], one->kind, one->width, one->symbols);
        used += (size_t)snprintf(buf + used, size - used, "%s%s", call > 0 ? ", " : "", value);
    }
    if (used + 2 < size) {
        snprintf(buf + used, size - used, "]");
    }
}

static int oc_find_stub(const char *function, const char *name);

/* `stub.arg` of an `args` key: the stub's index in oc_stubs and the
 * argument's index in its `args`; -1 when there is no such stub or argument. */
static int oc_arg_of(const char *function, const char *key, int *arg)
{
    const char *dot = strrchr(key, '.');
    char stub_name[OC_MAX_TEXT];
    int which;
    int idx;
    if (dot == NULL || (size_t)(dot - key) >= sizeof(stub_name)) {
        return -1;
    }
    memcpy(stub_name, key, (size_t)(dot - key));
    stub_name[dot - key] = '\0';
    which = oc_find_stub(function, stub_name);
    for (idx = 0; which >= 0 && idx < oc_stubs[which]->arg_count; idx++) {
        if (strcmp(oc_stubs[which]->args[idx].name, dot + 1) == 0) {
            *arg = idx;
            return which;
        }
    }
    return -1;
}

/* ----------------------------------------------------------- the suite */

typedef struct {
    const oc_function *fn;
    const char *name;
    int map_index;          /* in `functions` */
    const oc_node *spec;
    int rank;
    oc_axis axes[OC_MAX_AXES];
    int stub_of_call[OC_MAX_STUBS]; /* `calls`: index in oc_stubs */
    const char *call_names[OC_MAX_STUBS];
    int call_count;
    oc_cells cells;
    int full;
    oc_observed *seen;
    double tolerance;
    int passed;
    int failed;
    int crashed;
    int unchecked;
    int exited;
    int timed_out;
    /* cells not run: the function had timed out the hang limit times */
    int hang_skipped;
    int dropped;
    int mem_bad;       /* --memory: cells with a heap error */
    int mem_leaking;   /* --memory: cells whose call leaked */
    long long mem_leaked;
} oc_run;

/* A stub by name: "function.name" first (a function pointer parameter), then
 * "name". */
static int oc_find_stub(const char *function, const char *name)
{
    int idx;
    size_t flen = strlen(function);
    for (idx = 0; oc_stubs[idx] != NULL; idx++) {
        const char *known = oc_stubs[idx]->name;
        if (strncmp(known, function, flen) == 0 && known[flen] == '.' && strcmp(known + flen + 1, name) == 0) {
            return idx;
        }
    }
    for (idx = 0; oc_stubs[idx] != NULL; idx++) {
        if (strcmp(oc_stubs[idx]->name, name) == 0) {
            return idx;
        }
    }
    return -1;
}

static const oc_function *oc_find_function(const char *name)
{
    const oc_function *fn;
    for (fn = oc_functions; fn->name != NULL; fn++) {
        if (strcmp(fn->name, name) == 0) {
            return fn;
        }
    }
    return NULL;
}

static void oc_prepare(oc_run *run, int max_cases)
{
    const oc_node *params = oc_get(run->spec, "params");
    const oc_node *globals = oc_get(run->spec, "globals");
    const oc_node *stubs = oc_get(run->spec, "stubs");
    const oc_node *calls = oc_get(run->spec, "calls");
    const oc_node *combine = oc_get(run->spec, "combine");
    const oc_node *tolerance = oc_get(oc_get(run->spec, "expect"), "tolerance");
    const char *how = combine != NULL && combine->type == Y_SCALAR ? combine->text : "each";
    int idx;
    if (tolerance != NULL && tolerance->type == Y_SCALAR) {
        run->tolerance = strtod(tolerance->text, NULL);
    }
    for (idx = 0; idx < run->fn->param_count; idx++) {
        const oc_param *par = &run->fn->params[idx];
        const oc_node *from = par->section == OC_IN_GLOBALS ? globals : params;
        oc_axis *axis;
        if (par->kind == OC_LENGTH) {
            continue;
        }
        if (run->rank >= OC_MAX_AXES) {
            oc_die("%s: too many axes", run->name);
        }
        axis = &run->axes[run->rank++];
        axis->name = par->name;
        axis->param = idx;
        axis->kind = par->kind;
        axis->width = par->width;
        axis->symbols = par->symbols;
        if (oc_get(from, par->name) == NULL) {
            oc_die("%s: no axis for %s %s", run->name, par->section == OC_IN_GLOBALS ? "global" : "parameter", par->name);
        }
        oc_axis_build(axis, oc_get(from, par->name));
    }
    for (idx = 0; stubs != NULL && stubs->type == Y_MAP && idx < stubs->count; idx++) {
        int which = oc_find_stub(run->name, stubs->keys[idx]);
        oc_axis *axis;
        if (which < 0) {
            oc_die("%s: no stub %s in the harness", run->name, stubs->keys[idx]);
        }
        if (run->rank >= OC_MAX_AXES) {
            oc_die("%s: too many axes", run->name);
        }
        axis = &run->axes[run->rank++];
        axis->name = stubs->keys[idx];
        axis->param = -1;
        axis->stub = oc_stubs[which];
        axis->kind = oc_stubs[which]->ret_kind;
        axis->width = oc_stubs[which]->ret_width;
        axis->symbols = oc_stubs[which]->ret_symbols;
        oc_axis_build(axis, stubs->items[idx]);
    }
    for (idx = 0; calls != NULL && calls->type == Y_SEQ && idx < calls->count && idx < OC_MAX_STUBS; idx++) {
        int which = oc_find_stub(run->name, calls->items[idx]->text);
        if (which < 0) {
            oc_die("%s: no stub %s in the harness", run->name, calls->items[idx]->text);
        }
        run->stub_of_call[run->call_count] = which;
        run->call_names[run->call_count++] = calls->items[idx]->text;
    }
    run->cells.rank = run->rank;
    if (strcmp(how, "full") == 0) {
        double cells = 1.0;
        for (idx = 0; idx < run->rank; idx++) {
            cells *= run->axes[idx].count;
        }
        if (max_cases > 0 && cells > max_cases) {
            fprintf(stderr, "oc_testrt: %s: full would be %.0f cells, more than max_cases %d: pairwise instead\n", run->name, cells, max_cases);
            oc_combine_pairwise(&run->cells, run->axes, run->rank);
        } else {
            oc_combine_full(&run->cells, run->axes, run->rank);
            run->full = 1;
        }
    } else if (strcmp(how, "pairwise") == 0) {
        oc_combine_pairwise(&run->cells, run->axes, run->rank);
    } else if (strcmp(how, "each") == 0) {
        oc_combine_each(&run->cells, run->axes, run->rank, 0);
    } else {
        oc_die("%s: combine must be each, pairwise or full", run->name);
    }
    if (!run->full) {
        run->dropped = oc_cap(&run->cells, run->axes, run->rank, max_cases);
    }
    oc_sort_cells(&run->cells);
    {
        double grid = 1.0;
        for (idx = 0; idx < run->rank; idx++) {
            grid *= run->axes[idx].count;
        }
        if ((double)run->cells.count == grid) {
            run->full = 1; /* every cell of the grid: the tensors can be dense */
        }
    }
}

static void oc_arguments(const oc_run *run, const int *cell, oc_arg *args)
{
    int axis;
    int idx;
    memset(args, 0, sizeof(oc_arg) * OC_MAX_ARGS);
    for (idx = 0; oc_stubs[idx] != NULL; idx++) {
        oc_stubs[idx]->value = 0;
        if (idx < OC_MAX_STUBS) {
            oc_stub_sequence[idx] = NULL;
        }
    }
    for (axis = 0; axis < run->rank; axis++) {
        const oc_axis *one = &run->axes[axis];
        long long value = one->values[cell[axis]];
        if (one->param < 0 && one->sequences != NULL) {
            int which = oc_stub_index(one->stub);
            const oc_sequence *seq = &one->sequences[cell[axis]];
            if (which >= 0) {
                oc_stub_sequence[which] = seq;
            }
            one->stub->value = seq->values[0];
            continue;
        }
        if (one->param < 0) {
            one->stub->value = value;
            continue;
        }
        if (one->kind == OC_BUFFER) {
            args[one->param].buffer = one->buffers[cell[axis]];
        } else if (one->kind == OC_STRING) {
            args[one->param].text = one->texts[cell[axis]];
        } else if (one->kind == OC_FLOAT) {
            args[one->param].real = oc_real(value);
        } else {
            args[one->param].value = value;
        }
    }
}

/* Value `at` of an axis as text: a number, an enumerator, a string, a buffer. */
static void oc_axis_value_text(const oc_axis *one, int at, oc_text *out)
{
    char value[64];
    if (one->sequences != NULL) {
        const oc_sequence *seq = &one->sequences[at];
        int idx;
        oc_put(out, "[");
        for (idx = 0; idx < seq->count; idx++) {
            oc_value_text(value, sizeof(value), seq->values[idx], one->kind, one->width, one->symbols);
            oc_put(out, "%s%s", idx > 0 ? ", " : "", value);
        }
        oc_put(out, "]");
        return;
    }
    if (one->kind == OC_BUFFER) {
        const oc_buffer *buf = &one->buffers[at];
        int idx;
        if (buf->is_null) {
            oc_put(out, "null");
            return;
        }
        oc_put(out, "[");
        for (idx = 0; idx < buf->count; idx++) {
            oc_put(out, "%s%lld", idx > 0 ? ", " : "", buf->items[idx]);
        }
        oc_put(out, "]");
        return;
    }
    if (one->kind == OC_STRING) {
        const char *text = one->texts[at];
        const char *cur;
        if (text == NULL) {
            oc_put(out, "null");
            return;
        }
        oc_put(out, "\"");
        for (cur = text; *cur != '\0'; cur++) {
            oc_put(out, (*cur == '"' || *cur == '\\') ? "\\%c" : "%c", *cur);
        }
        oc_put(out, "\"");
        return;
    }
    if (one->kind == OC_POINTER) {
        oc_put(out, "%s", one->values[at] ? "null" : "object");
        return;
    }
    oc_value_text(value, sizeof(value), one->values[at], one->kind, one->width, one->symbols);
    oc_put(out, "%s", value);
}

static void oc_cell_args_text(const oc_run *run, const int *cell, oc_text *out)
{
    int axis;
    for (axis = 0; axis < run->rank; axis++) {
        oc_put(out, "%s%s: ", axis > 0 ? ", " : "", run->axes[axis].name);
        oc_axis_value_text(&run->axes[axis], cell[axis], out);
    }
}

/* The length of the UTF-8 sequence at `text`, 0 when it is not one. */
static int oc_utf8_length(const unsigned char *text)
{
    int count = text[0] >= 0xF0 && text[0] <= 0xF4 ? 4 : text[0] >= 0xE0 ? 3 : text[0] >= 0xC2 ? 2 : 0;
    int idx;
    if (text[0] >= 0xF5) {
        return 0;
    }
    for (idx = 1; idx < count; idx++) {
        if ((text[idx] & 0xC0) != 0x80) {
            return 0;
        }
    }
    return count;
}

/* A JSON string: control characters, and bytes that are not UTF-8 (a function
 * may return any bytes), as \u escapes. */
static void oc_json_string(oc_text *out, const char *text)
{
    const unsigned char *pos = (const unsigned char *)text;
    oc_put(out, "\"");
    while (*pos != '\0') {
        if (*pos == '"' || *pos == '\\') {
            oc_put(out, "\\%c", *pos);
        } else if (*pos < 0x20) {
            oc_put(out, "\\u%04x", (unsigned)*pos);
        } else if (*pos < 0x80) {
            oc_put(out, "%c", *pos);
        } else {
            int count = oc_utf8_length(pos);
            if (count == 0) {
                oc_put(out, "\\u%04x", (unsigned)*pos);
            } else {
                oc_put(out, "%.*s", count, (const char *)pos);
                pos += count - 1;
            }
        }
        pos++;
    }
    oc_put(out, "\"");
}

/* The tensor of output `out` in an expect block: `returns`, else
 * `outputs.<name>`. */
static const oc_node *oc_output_tensor(const oc_node *expect, const oc_output *out)
{
    if (strcmp(out->name, "returns") == 0) {
        return oc_get(expect, "returns");
    }
    return oc_get(oc_get(expect, "outputs"), out->name);
}

/* The state of a cell in the result. */
static const char *const oc_state_name[] = { "passed", "failed", "crashed", "unchecked", "recorded", "exited", "timeout" };

/* The cell has no outputs: it crashed, timed out or called exit(). */
static int oc_no_result(const oc_observed *seen)
{
    return seen->crashed != 0 || seen->exited;
}

/* The state of a cell that has no outputs (recorded runs and checks). */
static int oc_lost_state(const oc_observed *seen)
{
    if (seen->exited) {
        return 5;
    }
    return seen->crashed == SIGALRM ? 6 : 2;
}

/* One entry of a function's `cell_list` in the result: the cell's index, its
 * state, what each output held and what was expected ("" none), the stub call
 * counts, the problem. */
static void oc_cell_json(const oc_run *run, int at, int state, const oc_node *expect, const char *problem, oc_text *out)
{
    const int *cell = run->cells.index + at * run->rank;
    const oc_observed *seen = &run->seen[at];
    int idx;
    oc_put(out, "%s\n        { \"index\": [", at > 0 ? "," : "");
    for (idx = 0; idx < run->rank; idx++) {
        oc_put(out, "%s%d", idx > 0 ? ", " : "", cell[idx]);
    }
    oc_put(out, "], \"state\": \"%s\", \"values\": [", oc_state_name[state]);
    for (idx = 0; idx < run->fn->output_count; idx++) {
        const oc_output *one = &run->fn->outputs[idx];
        char got[OC_MAX_TEXT_OUT * 4 + 8];
        got[0] = '\0';
        if (!oc_no_result(seen)) {
            oc_seen_text(got, sizeof(got), seen, idx, one);
        }
        oc_put(out, "%s", idx > 0 ? ", " : "");
        oc_json_string(out, got);
    }
    oc_put(out, "], \"expected\": [");
    for (idx = 0; idx < run->fn->output_count; idx++) {
        const oc_node *want = oc_tensor_at(oc_output_tensor(expect, &run->fn->outputs[idx]), cell, run->rank);
        oc_put(out, "%s", idx > 0 ? ", " : "");
        oc_json_string(out, want != NULL ? want->text : "");
    }
    oc_put(out, "], \"calls\": [");
    for (idx = 0; idx < run->call_count; idx++) {
        oc_put(out, "%s%ld", idx > 0 ? ", " : "", oc_no_result(seen) ? 0L : seen->calls[run->stub_of_call[idx]]);
    }
    oc_put(out, "], \"problem\": ");
    oc_json_string(out, problem != NULL ? problem : "");
    oc_put(out, " }");
}

/* The axes of a function in the result: name, role, values. */
static void oc_axes_json(const oc_run *run, oc_text *out)
{
    int axis;
    oc_put(out, "[");
    for (axis = 0; axis < run->rank; axis++) {
        const oc_axis *one = &run->axes[axis];
        const char *role = "stub";
        int idx;
        if (one->param >= 0) {
            role = run->fn->params[one->param].section == OC_IN_GLOBALS ? "global" : "param";
        }
        oc_put(out, "%s\n        { \"name\": ", axis > 0 ? "," : "");
        oc_json_string(out, one->name);
        oc_put(out, ", \"role\": \"%s\", \"values\": [", role);
        for (idx = 0; idx < one->count; idx++) {
            oc_text value = { NULL, 0, 0 };
            oc_axis_value_text(one, idx, &value);
            oc_put(out, "%s", idx > 0 ? ", " : "");
            oc_json_string(out, value.data != NULL ? value.data : "");
            free(value.data);
        }
        oc_put(out, "] }");
    }
    oc_put(out, "%s]", run->rank > 0 ? "\n      " : "");
}

/* Compares one cell; mismatches go into `failures` (JSON) and stderr, every
 * cell into `cells_json`. */
static void oc_check(oc_run *run, int at, const oc_node *expect, oc_text *failures, oc_text *cells_json, int quiet)
{
    const int *cell = run->cells.index + at * run->rank;
    const oc_observed *seen = &run->seen[at];
    const oc_node *range = oc_get(expect, "returns_in");
    const oc_node *calls = oc_get(expect, "calls");
    const oc_node *arg_tensors = oc_get(expect, "args");
    int checked = 0;
    int bad = 0;
    int state = 2;
    int idx;
    oc_text why = { NULL, 0, 0 };
    const oc_node *exit_want = oc_tensor_at(oc_get(expect, "exits"), cell, run->rank);
    if (seen->exited) {
        run->exited++;
        if (exit_want == NULL || exit_want->type != Y_SCALAR) {
            oc_put(&why, "exit(%d), expected a return", seen->exit_code);
            bad = 1;
        } else if (atoi(exit_want->text) != seen->exit_code) {
            oc_put(&why, "exit(%d), expected exit(%s)", seen->exit_code, exit_want->text);
            bad = 1;
        } else {
            checked = 1;
        }
    } else if (seen->crashed == SIGALRM) {
        run->timed_out++;
        oc_put(&why, "timed out (5 s)");
        bad = 1;
        state = 6;
    } else if (seen->crashed != 0) {
        run->crashed++;
        oc_put(&why, "crashed (signal %d)", seen->crashed);
        bad = 1;
    } else if (exit_want != NULL && exit_want->type == Y_SCALAR) {
        oc_put(&why, "returned, expected exit(%s)", exit_want->text);
        bad = 1;
        run->failed++;
        state = 1;
    } else {
        for (idx = 0; idx < run->fn->output_count; idx++) {
            const oc_output *one = &run->fn->outputs[idx];
            const oc_node *want = oc_tensor_at(oc_output_tensor(expect, one), cell, run->rank);
            char got[OC_MAX_TEXT_OUT * 4 + 8];
            oc_seen_text(got, sizeof(got), seen, idx, one);
            if (want != NULL) {
                checked = 1;
                if (!oc_matches(want, seen, idx, one, run->tolerance, run->name)) {
                    oc_put(&why, "%s%s %s, expected %s", bad ? "; " : "", one->name, got, want->text);
                    bad = 1;
                }
            }
            if (strcmp(one->name, "returns") == 0 && range != NULL && range->type == Y_SEQ && range->count == 2) {
                int outside;
                checked = 1;
                if (one->kind == OC_FLOAT) {
                    double actual = oc_real(seen->values[idx]);
                    outside = isnan(actual) || actual < oc_real_scalar(range->items[0], one->width, run->name) || actual > oc_real_scalar(range->items[1], one->width, run->name);
                } else {
                    long long actual = oc_normal(seen->values[idx], one->kind, one->width);
                    long long low = oc_scalar(range->items[0], one->symbols, run->name);
                    long long high = oc_scalar(range->items[1], one->symbols, run->name);
                    outside = one->kind == OC_UINT ? ((unsigned long long)actual < (unsigned long long)low || (unsigned long long)actual > (unsigned long long)high) : (actual < low || actual > high);
                }
                if (outside) {
                    oc_put(&why, "%sreturns %s, outside returns_in [%s, %s]", bad ? "; " : "", got, range->items[0]->text, range->items[1]->text);
                    bad = 1;
                }
            }
        }
        for (idx = 0; idx < run->call_count; idx++) {
            const oc_node *want = oc_tensor_at(oc_get(calls, run->call_names[idx]), cell, run->rank);
            long made = seen->calls[run->stub_of_call[idx]];
            if (want != NULL) {
                checked = 1;
                if (oc_scalar(want, NULL, run->name) != made) {
                    oc_put(&why, "%s%s called %ld times, expected %s", bad ? "; " : "", run->call_names[idx], made, want->text);
                    bad = 1;
                }
            }
        }
        for (idx = 0; arg_tensors != NULL && arg_tensors->type == Y_MAP && idx < arg_tensors->count; idx++) {
            const oc_node *want = oc_tensor_node(arg_tensors->items[idx], cell, run->rank);
            int arg = -1;
            int which = oc_arg_of(run->name, arg_tensors->keys[idx], &arg);
            if (which < 0) {
                oc_die("%s: expect args: no recorded argument %s", run->name, arg_tensors->keys[idx]);
            }
            if (want != NULL) {
                const oc_output *one = &oc_stubs[which]->args[arg];
                long made = seen->calls[which] < OC_MAX_CALLS ? seen->calls[which] : OC_MAX_CALLS;
                int same = want->type == Y_SEQ && want->count == made;
                int call;
                char got[OC_MAX_CALLS * 72 + 8];
                for (call = 0; same && call < made; call++) {
                    same = oc_value_matches(want->items[call], seen->args[which][call][arg], one, run->tolerance, run->name);
                }
                checked = 1;
                if (!same) {
                    int item;
                    oc_args_text(got, sizeof(got), seen, which, arg);
                    oc_put(&why, "%s%s %s, expected [", bad ? "; " : "", arg_tensors->keys[idx], got);
                    for (item = 0; want->type == Y_SEQ && item < want->count; item++) {
                        oc_put(&why, "%s%s", item > 0 ? ", " : "", want->items[item]->text != NULL ? want->items[item]->text : "?");
                    }
                    oc_put(&why, "]");
                    bad = 1;
                }
            }
        }
        if (bad) {
            run->failed++;
            state = 1;
        } else if (checked) {
            run->passed++;
            state = 0;
        } else {
            run->unchecked++;
            state = 3;
        }
    }
    if (seen->exited) {
        /* an expected exit passes, any other fails */
        if (bad) {
            run->failed++;
            state = 1;
        } else {
            run->passed++;
            state = 0;
        }
    }
    oc_cell_json(run, at, state, expect, why.data, cells_json);
    if (bad) {
        oc_text args = { NULL, 0, 0 };
        oc_cell_args_text(run, cell, &args);
        if (!quiet) {
            fprintf(stderr, "FAIL %s(%s): %s\n", run->name, args.data != NULL ? args.data : "", why.data);
        }
        if (failures->len > 0) {
            oc_put(failures, ",");
        }
        oc_put(failures, "\n        { \"at\": [");
        for (idx = 0; idx < run->rank; idx++) {
            oc_put(failures, "%s%d", idx > 0 ? ", " : "", cell[idx]);
        }
        oc_put(failures, "], \"args\": ");
        oc_json_string(failures, args.data != NULL ? args.data : "");
        oc_put(failures, ", \"problem\": ");
        oc_json_string(failures, why.data);
        oc_put(failures, " }");
        free(args.data);
    }
    free(why.data);
}

/* --------------------------------------------------------- --record */

/* What a tensor holds: output `index` of the function, or (calls) the call
 * count of stub `index` of `calls`. */
typedef struct {
    int calls;
    int index;
    int arg;   /* >= 0: argument `arg` of stub `index` of oc_stubs, per call */
} oc_what;

static void oc_tensor_value(const oc_run *run, int at, oc_what what, char *buf, size_t size)
{
    const oc_observed *seen = &run->seen[at];
    if (oc_no_result(seen)) {
        snprintf(buf, size, "null");
    } else if (what.arg >= 0) {
        oc_args_text(buf, size, seen, what.index, what.arg);
    } else if (what.calls) {
        snprintf(buf, size, "%ld", seen->calls[run->stub_of_call[what.index]]);
    } else {
        const oc_output *one = &run->fn->outputs[what.index];
        oc_seen_text(buf, size, seen, what.index, one);
    }
}

/* Dense, for a full matrix of one or two axes: the cells are in row-major
 * order, so cell k of the tensor is cell k of the run.  One axis: one flow list;
 * two axes: one row per value of the first axis. */
static void oc_dense(const oc_run *run, oc_text *out, const char *pad, oc_what what)
{
    int width = run->rank == 2 ? run->axes[1].count : run->cells.count;
    int rows = run->rank == 2 ? run->axes[0].count : 1;
    int row;
    char value[OC_MAX_TEXT_OUT * 4 + 8];
    if (run->rank < 2) {
        int idx;
        oc_put(out, " [");
        for (idx = 0; idx < run->cells.count; idx++) {
            oc_tensor_value(run, idx, what, value, sizeof(value));
            oc_put(out, "%s%s", idx > 0 ? ", " : "", value);
        }
        oc_put(out, "]\n");
        return;
    }
    oc_put(out, "\n");
    for (row = 0; row < rows; row++) {
        int col;
        oc_put(out, "%s- [", pad);
        for (col = 0; col < width; col++) {
            oc_tensor_value(run, row * width + col, what, value, sizeof(value));
            oc_put(out, "%s%s", col > 0 ? ", " : "", value);
        }
        oc_put(out, "]\n");
    }
}

static void oc_sparse(const oc_run *run, oc_text *out, const char *pad, oc_what what)
{
    int idx;
    char value[OC_MAX_TEXT_OUT * 4 + 8];
    oc_put(out, "\n");
    for (idx = 0; idx < run->cells.count; idx++) {
        const int *cell = run->cells.index + idx * run->rank;
        int axis;
        if (oc_no_result(&run->seen[idx])) {
            continue;
        }
        if (what.arg >= 0 && run->seen[idx].calls[what.index] == 0) {
            continue; /* no call: `calls` says so */
        }
        oc_tensor_value(run, idx, what, value, sizeof(value));
        oc_put(out, "%s- { at: [", pad);
        for (axis = 0; axis < run->rank; axis++) {
            oc_put(out, "%s%d", axis > 0 ? ", " : "", cell[axis]);
        }
        oc_put(out, "], value: %s }\n", value);
    }
}

static void oc_tensor(const oc_run *run, oc_text *out, const char *pad, oc_what what)
{
    if (run->full && run->rank <= 2) {
        oc_dense(run, out, pad, what);
    } else {
        oc_sparse(run, out, pad, what);
    }
}

/* The recorded arguments of the stubs the function calls: `args:`, one tensor
 * per `stub.arg`, each value the list of the argument's values per call. */
static void oc_expect_args(const oc_run *run, oc_text *out)
{
    oc_what what;
    int idx;
    int head = 0;
    what.calls = 0;
    for (idx = 0; idx < run->call_count; idx++) {
        const oc_stub *stub = oc_stubs[run->stub_of_call[idx]];
        int arg;
        for (arg = 0; arg < stub->arg_count && arg < OC_MAX_STUB_ARGS; arg++) {
            if (!head) {
                oc_put(out, "      args:\n");
                head = 1;
            }
            what.index = run->stub_of_call[idx];
            what.arg = arg;
            oc_put(out, "        %s.%s:", run->call_names[idx], stub->args[arg].name);
            oc_tensor(run, out, "          ", what);
        }
    }
}

/* The cells whose function called exit(): `exits:`, a sparse tensor of the
 * exit codes.  Nothing when no cell exited. */
static void oc_expect_exits(const oc_run *run, oc_text *out)
{
    int idx;
    int head = 0;
    for (idx = 0; idx < run->cells.count; idx++) {
        const int *cell = run->cells.index + idx * run->rank;
        int axis;
        if (!run->seen[idx].exited) {
            continue;
        }
        if (!head) {
            oc_put(out, "      exits:\n");
            head = 1;
        }
        oc_put(out, "        - { at: [");
        for (axis = 0; axis < run->rank; axis++) {
            oc_put(out, "%s%d", axis > 0 ? ", " : "", cell[axis]);
        }
        oc_put(out, "], value: %d }\n", run->seen[idx].exit_code);
    }
}

/* The new `expect:` block of a function: oracle, kept returns_in and
 * tolerance lines, and the recorded tensors. */
static void oc_expect_text(const oc_run *run, const oc_doc *doc, oc_text *out)
{
    const oc_node *expect = oc_get(run->spec, "expect");
    int range = oc_index_of(expect, "returns_in");
    int tolerance = oc_index_of(expect, "tolerance");
    int others = 0;
    int idx;
    oc_what what;
    oc_put(out, "    expect:\n");
    oc_put(out, "      oracle: recorded\n");
    if (range >= 0) {
        oc_put(out, "%s\n", doc->lines[expect->key_line[range]]);
    }
    if (tolerance >= 0) {
        oc_put(out, "%s\n", doc->lines[expect->key_line[tolerance]]);
    }
    what.calls = 0;
    what.arg = -1;
    for (idx = 0; idx < run->fn->output_count; idx++) {
        if (strcmp(run->fn->outputs[idx].name, "returns") == 0) {
            what.index = idx;
            oc_put(out, "      returns:");
            oc_tensor(run, out, "        ", what);
        } else {
            others++;
        }
    }
    if (others > 0) {
        oc_put(out, "      outputs:\n");
        for (idx = 0; idx < run->fn->output_count; idx++) {
            if (strcmp(run->fn->outputs[idx].name, "returns") != 0) {
                what.index = idx;
                oc_put(out, "        %s:", run->fn->outputs[idx].name);
                oc_tensor(run, out, "          ", what);
            }
        }
    }
    oc_expect_exits(run, out);
    if (run->call_count > 0) {
        what.calls = 1;
        oc_put(out, "      calls:\n");
        for (idx = 0; idx < run->call_count; idx++) {
            what.index = idx;
            oc_put(out, "        %s:", run->call_names[idx]);
            oc_tensor(run, out, "          ", what);
        }
        oc_expect_args(run, out);
    }
}

static int oc_specified(const oc_node *spec)
{
    const oc_node *oracle = oc_get(oc_get(spec, "expect"), "oracle");
    return oracle != NULL && oracle->type == Y_SCALAR && strcmp(oracle->text, "specified") == 0;
}

static void oc_record(const char *file, const oc_doc *doc, const oc_node *functions, oc_run *runs, int run_count)
{
    oc_text out = { NULL, 0, 0 };
    int line = 0;
    int idx;
    FILE *target;
    for (idx = 0; idx < functions->count; idx++) {
        const oc_run *run = NULL;
        const oc_node *spec = functions->items[idx];
        int end = functions->end_line[idx];
        int which;
        int expect;
        for (which = 0; which < run_count; which++) {
            if (runs[which].map_index == idx) {
                run = &runs[which];
            }
        }
        if (run == NULL || oc_specified(spec)) {
            continue;
        }
        expect = oc_index_of(spec, "expect");
        /* copy up to the expect block (or the end of the function block) */
        {
            int stop = expect >= 0 ? spec->key_line[expect] : end + 1;
            for (; line < stop; line++) {
                oc_put(&out, "%s\n", doc->lines[line]);
            }
        }
        oc_expect_text(run, doc, &out);
        line = expect >= 0 ? spec->end_line[expect] + 1 : end + 1;
        /* keep what followed the expect block inside the function block */
        for (; line <= end; line++) {
            oc_put(&out, "%s\n", doc->lines[line]);
        }
    }
    for (; line < doc->count; line++) {
        oc_put(&out, "%s\n", doc->lines[line]);
    }
    target = fopen(file, "wb");
    if (target == NULL) {
        oc_die("cannot write %s", file);
    }
    fwrite(out.data, 1, out.len, target);
    fclose(target);
    free(out.data);
}

/* ----------------------------------------------------------------- main */

/* The entry of one function in the result JSON. */
/* --memory: a cell's heap findings, as failures ("memory: ..." fails the
 * run, "leak: ..." does not). */
static void oc_memory_cell(oc_run *run, int at, oc_text *failures, int quiet)
{
    const int *cell = run->cells.index + at * run->rank;
    const oc_observed *seen = &run->seen[at];
    oc_text args = { NULL, 0, 0 };
    char why[240];
    int idx;
    if (seen->mem_errors == 0 && seen->mem_leaks == 0) {
        return;
    }
    if (seen->mem_errors > 0) {
        run->mem_bad++;
        snprintf(why, sizeof(why), "memory: %s%s", seen->mem_text, seen->mem_errors > 1 ? " (and more)" : "");
    } else {
        snprintf(why, sizeof(why), "leak: %s", seen->mem_text);
    }
    if (seen->mem_leaks > 0) {
        run->mem_leaking++;
        run->mem_leaked += seen->mem_leaked;
    }
    oc_cell_args_text(run, cell, &args);
    if (!quiet) {
        fprintf(stderr, "%s %s(%s): %s\n", seen->mem_errors > 0 ? "MEMORY" : "LEAK", run->name, args.data != NULL ? args.data : "", why);
    }
    if (failures->len > 0) {
        oc_put(failures, ",");
    }
    oc_put(failures, "\n        { \"at\": [");
    for (idx = 0; idx < run->rank; idx++) {
        oc_put(failures, "%s%d", idx > 0 ? ", " : "", cell[idx]);
    }
    oc_put(failures, "], \"args\": ");
    oc_json_string(failures, args.data != NULL ? args.data : "");
    oc_put(failures, ", \"problem\": ");
    oc_json_string(failures, why);
    oc_put(failures, " }");
    free(args.data);
}

static void oc_function_json(const oc_run *run, const char *cells_json, const char *failures, oc_text *json)
{
    const oc_node *spec = run->spec;
    const oc_node *oracle = oc_get(oc_get(spec, "expect"), "oracle");
    oc_text axes_json = { NULL, 0, 0 };
    int idx;
    oc_put(json, "\n    { \"name\": ");
    oc_json_string(json, run->name);
    oc_axes_json(run, &axes_json);
    oc_put(json, ", \"line\": %d, \"combine\": \"%s\", \"oracle\": \"%s\",",
           oc_get(spec, "line") != NULL ? (int)oc_scalar(oc_get(spec, "line"), NULL, run->name) : 0,
           oc_get(spec, "combine") != NULL ? oc_get(spec, "combine")->text : "each",
           oracle != NULL && oracle->type == Y_SCALAR ? oracle->text : "none");
    oc_put(json, "\n      \"cells\": %d, \"passed\": %d, \"failed\": %d, \"crashed\": %d, \"unchecked\": %d, \"exited\": %d, \"timed_out\": %d, \"dropped\": %d,\n      \"axes\": %s,\n      \"outputs\": [",
           run->cells.count, run->passed, run->failed, run->crashed, run->unchecked, run->exited, run->timed_out, run->dropped,
           axes_json.data != NULL ? axes_json.data : "[]");
    for (idx = 0; idx < run->fn->output_count; idx++) {
        oc_put(json, "%s", idx > 0 ? ", " : "");
        oc_json_string(json, run->fn->outputs[idx].name);
    }
    if (oc_memory) {
        oc_put(json, "],\n      \"memory_errors\": %d, \"leaking_cells\": %d, \"leaked_bytes\": %lld,\n      \"calls\": [", run->mem_bad, run->mem_leaking, run->mem_leaked);
    } else {
        oc_put(json, "],\n      \"calls\": [");
    }
    for (idx = 0; idx < run->call_count; idx++) {
        oc_put(json, "%s", idx > 0 ? ", " : "");
        oc_json_string(json, run->call_names[idx]);
    }
    oc_put(json, "],\n      \"cell_list\": [%s%s],\n      \"failures\": [%s%s] }",
           cells_json != NULL ? cells_json : "", cells_json != NULL && cells_json[0] != '\0' ? "\n      " : "",
           failures != NULL ? failures : "", failures != NULL && failures[0] != '\0' ? "\n      " : "");
    free(axes_json.data);
}

int main(int argc, char **argv)
{
    const char *suite = NULL;
    const char *result = NULL;
    int record = 0;
    int use_fork = 1;
    int quiet = 0;
    int idx;
    oc_doc doc;
    oc_node *root;
    const oc_node *functions;
    const oc_node *max_node;
    int max_cases = 64;
    int at = 0;
    int last = 0;
    oc_run *runs;
    int run_count = 0;
    int bad = 0;
    oc_text json = { NULL, 0, 0 };
    for (idx = 1; idx < argc; idx++) {
        if (strcmp(argv[idx], "--suite") == 0 && idx + 1 < argc) {
            suite = argv[++idx];
        } else if (strcmp(argv[idx], "--result") == 0 && idx + 1 < argc) {
            result = argv[++idx];
        } else if (strcmp(argv[idx], "--record") == 0) {
            record = 1;
        } else if (strcmp(argv[idx], "--no-fork") == 0) {
            use_fork = 0;
        } else if (strcmp(argv[idx], "--quiet") == 0) {
            quiet = 1;
        } else if (strcmp(argv[idx], "--memory") == 0) {
            oc_memory = 1;
        } else if (strcmp(argv[idx], "--hang-limit") == 0 && idx + 1 < argc) {
            oc_hang_limit = atoi(argv[++idx]);
        } else if (strcmp(argv[idx], "--fail-alloc") == 0 && idx + 1 < argc) {
            oc_memory = 1;
            oc_fail_alloc = atoi(argv[++idx]);
        } else {
            fprintf(stderr, "usage: %s --suite FILE [--record] [--result FILE] [--no-fork] [--quiet] [--memory] [--fail-alloc N] [--hang-limit N]\n", argv[0]);
            return 2;
        }
    }
    if (suite == NULL) {
        fprintf(stderr, "usage: %s --suite FILE [--record] [--result FILE] [--no-fork] [--quiet] [--memory] [--fail-alloc N] [--hang-limit N]\n", argv[0]);
        return 2;
    }
    if (oc_memory && (oc_mem_start == NULL || oc_mem_stop == NULL)) {
        fprintf(stderr, "%s: --memory needs the binary linked with oc_memrt.c\n", argv[0]);
        return 2;
    }
    doc = oc_read_doc(suite);
    root = oc_parse_block(&doc, &at, 0, &last);
    functions = oc_get(root, "functions");
    max_node = oc_get(root, "max_cases");
    if (max_node != NULL) {
        max_cases = (int)oc_scalar(max_node, NULL, "max_cases");
    }
    if (functions == NULL) {
        oc_die("%s: no functions", suite);
    }
    if (functions->type != Y_MAP) {
        /* `functions:` without entries: a unit without a function to test */
        static oc_node none;
        none.type = Y_MAP;
        functions = &none;
    }
    runs = (oc_run *)oc_alloc(sizeof(oc_run) * (size_t)(functions->count + 1));
    oc_put(&json, "{\n  \"suite\": ");
    oc_json_string(&json, suite);
    oc_put(&json, ",\n  \"source\": ");
    oc_json_string(&json, oc_get(root, "suite") != NULL && oc_get(root, "suite")->type == Y_SCALAR ? oc_get(root, "suite")->text : "");
    oc_put(&json, ",\n  \"mode\": \"%s\",\n  \"functions\": [", record ? "record" : "check");
    for (idx = 0; idx < functions->count; idx++) {
        oc_run *run;
        const oc_node *spec = functions->items[idx];
        const oc_node *expect = oc_get(spec, "expect");
        int cell;
        int hangs = 0;
        oc_text failures = { NULL, 0, 0 };
        oc_text cells_json = { NULL, 0, 0 };
        const char *combine_text;
        if (oc_get(spec, "skipped") != NULL) {
            continue;
        }
        if (oc_find_function(functions->keys[idx]) == NULL) {
            /* left out of this build (-DOC_SKIP_<function>): kept as it is */
            fprintf(stderr, "oc_testrt: %s: %s is not in this build of the harness\n", suite, functions->keys[idx]);
            continue;
        }
        run = &runs[run_count++];
        run->name = functions->keys[idx];
        run->map_index = idx;
        run->spec = spec;
        run->fn = oc_find_function(run->name);
        oc_prepare(run, max_cases);
        run->seen = (oc_observed *)oc_alloc(sizeof(oc_observed) * (size_t)(run->cells.count > 0 ? run->cells.count : 1));
        for (cell = 0; cell < run->cells.count; cell++) {
            oc_arg args[OC_MAX_ARGS];
            if (use_fork && oc_hang_limit > 0 && hangs >= oc_hang_limit) {
                /* a function that keeps hanging (the limit reached among its
                 * last 16 cells): its other cells count as timed out without
                 * costing 5 s each; a slow function that times out now and
                 * then on a busy machine keeps running */
                memset(&run->seen[cell], 0, sizeof(run->seen[cell]));
                run->seen[cell].crashed = SIGALRM;
                run->hang_skipped++;
                continue;
            }
            oc_arguments(run, run->cells.index + cell * run->rank, args);
            oc_run_cell(run->fn, args, use_fork, &run->seen[cell]);
            /* `hangs` counts the timeouts among the last 16 cells run */
            if (run->seen[cell].crashed == SIGALRM) {
                hangs++;
            }
            if (cell >= 16 && run->seen[cell - 16].crashed == SIGALRM) {
                hangs--;
            }
        }
        if (!record || oc_specified(spec)) {
            for (cell = 0; cell < run->cells.count; cell++) {
                oc_check(run, cell, expect, &failures, &cells_json, quiet);
            }
        } else {
            for (cell = 0; cell < run->cells.count; cell++) {
                const oc_observed *seen = &run->seen[cell];
                if (seen->exited) {
                    run->exited++;
                } else if (seen->crashed == SIGALRM) {
                    run->timed_out++;
                } else if (seen->crashed) {
                    run->crashed++;
                }
                oc_cell_json(run, cell, oc_no_result(seen) ? oc_lost_state(seen) : 4, NULL, NULL, &cells_json);
            }
        }
        for (cell = 0; oc_memory && cell < run->cells.count; cell++) {
            oc_memory_cell(run, cell, &failures, quiet);
        }
        if (run->failed > 0 || run->crashed > 0 || run->timed_out > 0 || run->mem_bad > 0) {
            bad = 1;
        }
        combine_text = oc_get(spec, "combine") != NULL ? oc_get(spec, "combine")->text : "each";
        if (!quiet) {
            if (record && !oc_specified(spec)) {
                printf("%-24s %-8s %4d cells recorded, %d crashed%s", run->name, combine_text, run->cells.count, run->crashed, run->dropped > 0 ? " (cells dropped by max_cases)" : "");
            } else {
                printf("%-24s %-8s %4d cells: %d passed, %d failed, %d crashed, %d unchecked", run->name, combine_text, run->cells.count, run->passed, run->failed, run->crashed, run->unchecked);
            }
            if (run->exited > 0 || run->timed_out > 0) {
                printf(" (%d exited, %d timed out)", run->exited, run->timed_out);
            }
            if (run->hang_skipped > 0) {
                printf(" (%d cells not run after %d timeouts)", run->hang_skipped, oc_hang_limit);
            }
            if (oc_memory) {
                printf("; memory: %d cells with errors, %d cells leaked %lld bytes", run->mem_bad, run->mem_leaking, run->mem_leaked);
            }
            printf("\n");
        }
        oc_put(&json, "%s", run_count > 1 ? "," : "");
        oc_function_json(run, cells_json.data, failures.data, &json);
        free(failures.data);
        free(cells_json.data);
    }
    oc_put(&json, "\n  ]\n}\n");
    if (record) {
        oc_record(suite, &doc, functions, runs, run_count);
    }
    if (result != NULL) {
        FILE *target = fopen(result, "wb");
        if (target == NULL) {
            oc_die("cannot write %s", result);
        }
        fwrite(json.data, 1, json.len, target);
        fclose(target);
    }
    free(json.data);
    return bad ? 1 : 0;
}
