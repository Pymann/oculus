/* Oculus test runtime (doc/testgen.md).  Linked with a generated harness, it is
 * the test binary:
 *
 *   <binary> --suite FILE [--record] [--result FILE] [--no-fork] [--quiet]
 *
 * It reads the YAML suite, expands each function's parameter matrix into cells
 * (combine: each | pairwise | full), runs every cell through the harness'
 * adapter and compares the outputs with the expectation tensors of the suite:
 * `returns` and `calls.<stub>`, dense (nested lists, one axis per level) or
 * sparse (`- { at: [i, j], value: v }`), and the property `returns_in`.
 * --record writes the observed outputs into the suite instead, as the tensors of
 * every function whose oracle is not `specified`.
 *
 * Exit code: 0 every checked cell passed, 1 a cell failed or crashed, 2 error.
 *
 * Only a fixed subset of YAML is read: block mappings, block sequences of flow
 * values, flow mappings and sequences, plain and double-quoted scalars, `#`
 * comments.  This file is part of Oculus and copied next to the harness. */
#define _POSIX_C_SOURCE 200809L
#include "oc_testrt.h"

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
                flow->pos++;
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
            while (*flow->pos != '\0' && *flow->pos != ':') {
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
        if (copy[idx] == '"') {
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
            const char *colon = strchr(text, ':');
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
        oc_axis_push(axis, oc_scalar(list->items[idx], axis->symbols, axis->name), 0);
    }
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
static void oc_axis_build(oc_axis *axis, const oc_node *spec)
{
    const oc_node *random = oc_get(spec, "random");
    const oc_node *buffers = oc_get(spec, "buffers");
    int idx;
    if (spec == NULL || spec->type != Y_MAP) {
        oc_die("axis %s: expected a mapping", axis->name);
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
            unsigned long long raw = oc_splitmix(&state);
            long long value = span == 0 ? (long long)raw : (long long)((unsigned long long)low + raw % span);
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

long long oc_stub_enter(oc_stub *stub)
{
    stub->calls++;
    return stub->value;
}

typedef struct {
    int crashed;     /* signal number, or -1: no result */
    long long value;
    long calls[OC_MAX_STUBS];
} oc_observed;

static int oc_stub_count(void)
{
    int count = 0;
    while (oc_stubs[count] != NULL) {
        count++;
    }
    return count;
}

static void oc_run_cell(const oc_function *fn, const oc_arg *args, int use_fork, oc_observed *seen)
{
    int stubs = oc_stub_count();
    int idx;
    oc_out out;
    memset(seen, 0, sizeof(*seen));
    for (idx = 0; idx < stubs; idx++) {
        oc_stubs[idx]->calls = 0;
    }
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
            alarm(5);
            memset(&mine, 0, sizeof(mine));
            out.value = 0;
            fn->run(args, &out);
            mine.value = out.value;
            for (idx = 0; idx < stubs && idx < OC_MAX_STUBS; idx++) {
                mine.calls[idx] = oc_stubs[idx]->calls;
            }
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
        }
        close(pipe_fd[0]);
        waitpid(child, &status, 0);
        if (WIFSIGNALED(status)) {
            seen->crashed = WTERMSIG(status);
        }
        return;
    }
    out.value = 0;
    fn->run(args, &out);
    seen->value = out.value;
    for (idx = 0; idx < stubs && idx < OC_MAX_STUBS; idx++) {
        seen->calls[idx] = oc_stubs[idx]->calls;
    }
}

/* ------------------------------------------------------- expectations */

/* The value of a tensor at `cell`: dense (nested lists) or sparse
 * (`- { at: [...], value: v }`).  NULL when the tensor has no such cell. */
static const oc_node *oc_tensor_at(const oc_node *tensor, const int *cell, int rank)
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
    return tensor != NULL && tensor->type == Y_SCALAR ? tensor : NULL;
}

static void oc_value_text(char *buf, size_t size, long long value, oc_kind kind, const oc_symbol *symbols)
{
    const char *name = oc_symbol_name(symbols, value);
    if (kind == OC_ENUM && name != NULL) {
        snprintf(buf, size, "%s", name);
    } else if (kind == OC_UINT) {
        snprintf(buf, size, "%llu", (unsigned long long)value);
    } else {
        snprintf(buf, size, "%lld", value);
    }
}

/* The value an unsigned return of `width` bits really has (the adapter widens
 * it to long long). */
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
    int passed;
    int failed;
    int crashed;
    int unchecked;
    int dropped;
} oc_run;

static int oc_find_stub(const char *name)
{
    int idx;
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
    const oc_node *stubs = oc_get(run->spec, "stubs");
    const oc_node *calls = oc_get(run->spec, "calls");
    const oc_node *combine = oc_get(run->spec, "combine");
    const char *how = combine != NULL && combine->type == Y_SCALAR ? combine->text : "each";
    int idx;
    for (idx = 0; idx < run->fn->param_count; idx++) {
        const oc_param *par = &run->fn->params[idx];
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
        if (oc_get(params, par->name) == NULL) {
            oc_die("%s: no axis for parameter %s", run->name, par->name);
        }
        oc_axis_build(axis, oc_get(params, par->name));
    }
    for (idx = 0; stubs != NULL && stubs->type == Y_MAP && idx < stubs->count; idx++) {
        int which = oc_find_stub(stubs->keys[idx]);
        oc_axis *axis;
        if (which < 0) {
            oc_die("%s: no stub %s in the harness", run->name, stubs->keys[idx]);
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
        int which = oc_find_stub(calls->items[idx]->text);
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
    }
    for (axis = 0; axis < run->rank; axis++) {
        const oc_axis *one = &run->axes[axis];
        if (one->param >= 0) {
            if (one->kind == OC_BUFFER) {
                args[one->param].buffer = one->buffers[cell[axis]];
            } else {
                args[one->param].value = one->values[cell[axis]];
            }
        } else {
            one->stub->value = one->values[cell[axis]];
        }
    }
}

/* Value `at` of an axis as text: a number, an enumerator, or a buffer. */
static void oc_axis_value_text(const oc_axis *one, int at, oc_text *out)
{
    char value[64];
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
    oc_value_text(value, sizeof(value), one->values[at], one->kind, one->symbols);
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

static void oc_json_string(oc_text *out, const char *text)
{
    oc_put(out, "\"");
    for (; *text != '\0'; text++) {
        if (*text == '"' || *text == '\\') {
            oc_put(out, "\\%c", *text);
        } else {
            oc_put(out, "%c", *text);
        }
    }
    oc_put(out, "\"");
}

/* The state of a cell in the result. */
static const char *const oc_state_name[] = { "passed", "failed", "crashed", "unchecked", "recorded" };

/* One entry of a function's `cell_list` in the result: the cell's index, its
 * state, what it returned, what was expected and the stub call counts. */
static void oc_cell_json(const oc_run *run, int at, int state, const char *expected, const char *problem, oc_text *out)
{
    const int *cell = run->cells.index + at * run->rank;
    const oc_observed *seen = &run->seen[at];
    char got[64];
    int idx;
    got[0] = '\0';
    if (!seen->crashed && run->fn->ret_kind != OC_VOID) {
        oc_value_text(got, sizeof(got), oc_normal(seen->value, run->fn->ret_kind, run->fn->ret_width), run->fn->ret_kind, run->fn->ret_symbols);
    }
    oc_put(out, "%s\n        { \"index\": [", at > 0 ? "," : "");
    for (idx = 0; idx < run->rank; idx++) {
        oc_put(out, "%s%d", idx > 0 ? ", " : "", cell[idx]);
    }
    oc_put(out, "], \"state\": \"%s\", \"returns\": ", oc_state_name[state]);
    oc_json_string(out, got);
    oc_put(out, ", \"expected\": ");
    oc_json_string(out, expected != NULL ? expected : "");
    oc_put(out, ", \"calls\": [");
    for (idx = 0; idx < run->call_count; idx++) {
        oc_put(out, "%s%ld", idx > 0 ? ", " : "", seen->crashed ? 0L : seen->calls[run->stub_of_call[idx]]);
    }
    oc_put(out, "], \"problem\": ");
    oc_json_string(out, problem != NULL ? problem : "");
    oc_put(out, " }");
}

/* The axes of a function in the result: name, parameter or stub, values. */
static void oc_axes_json(const oc_run *run, oc_text *out)
{
    int axis;
    oc_put(out, "[");
    for (axis = 0; axis < run->rank; axis++) {
        const oc_axis *one = &run->axes[axis];
        int idx;
        oc_put(out, "%s\n        { \"name\": ", axis > 0 ? "," : "");
        oc_json_string(out, one->name);
        oc_put(out, ", \"role\": \"%s\", \"values\": [", one->param >= 0 ? "param" : "stub");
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
    const oc_node *returns = oc_get(expect, "returns");
    const oc_node *range = oc_get(expect, "returns_in");
    const oc_node *calls = oc_get(expect, "calls");
    long long actual = oc_normal(seen->value, run->fn->ret_kind, run->fn->ret_width);
    int checked = 0;
    int bad = 0;
    int state = 2;
    const char *expected_text = NULL;
    int idx;
    oc_text why = { NULL, 0, 0 };
    if (seen->crashed != 0) {
        run->crashed++;
        oc_put(&why, "crashed (signal %d)", seen->crashed);
        bad = 1;
    } else {
        char got[64];
        oc_value_text(got, sizeof(got), actual, run->fn->ret_kind, run->fn->ret_symbols);
        if (run->fn->ret_kind != OC_VOID) {
            const oc_node *want = oc_tensor_at(returns, cell, run->rank);
            if (want != NULL) {
                long long expected = oc_scalar(want, run->fn->ret_symbols, run->name);
                expected_text = want->text;
                checked = 1;
                if (oc_normal(expected, run->fn->ret_kind, run->fn->ret_width) != actual) {
                    oc_put(&why, "returns %s, expected %s", got, want->text);
                    bad = 1;
                }
            }
            if (range != NULL && range->type == Y_SEQ && range->count == 2) {
                long long low = oc_scalar(range->items[0], run->fn->ret_symbols, run->name);
                long long high = oc_scalar(range->items[1], run->fn->ret_symbols, run->name);
                int outside = run->fn->ret_kind == OC_UINT ? ((unsigned long long)actual < (unsigned long long)low || (unsigned long long)actual > (unsigned long long)high) : (actual < low || actual > high);
                checked = 1;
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
    oc_cell_json(run, at, state, expected_text, why.data, cells_json);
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

typedef enum { OC_OUT_RETURNS, OC_OUT_CALLS } oc_output;

static long long oc_output_of(const oc_run *run, int at, oc_output what, int call)
{
    const oc_observed *seen = &run->seen[at];
    if (what == OC_OUT_RETURNS) {
        return oc_normal(seen->value, run->fn->ret_kind, run->fn->ret_width);
    }
    return seen->calls[run->stub_of_call[call]];
}

static void oc_output_text(const oc_run *run, char *buf, size_t size, long long value, oc_output what)
{
    if (what == OC_OUT_RETURNS) {
        oc_value_text(buf, size, value, run->fn->ret_kind, run->fn->ret_symbols);
    } else {
        snprintf(buf, size, "%lld", value);
    }
}

/* Dense, for a full matrix of one or two axes: the cells are in row-major
 * order, so cell k of the tensor is cell k of the run.  One axis: one flow list;
 * two axes: one row per value of the first axis. */
static void oc_dense(const oc_run *run, oc_text *out, const char *pad, oc_output what, int call)
{
    int width = run->rank == 2 ? run->axes[1].count : run->cells.count;
    int rows = run->rank == 2 ? run->axes[0].count : 1;
    int row;
    char value[64];
    if (run->rank < 2) {
        int idx;
        oc_put(out, " [");
        for (idx = 0; idx < run->cells.count; idx++) {
            oc_output_text(run, value, sizeof(value), oc_output_of(run, idx, what, call), what);
            oc_put(out, "%s%s", idx > 0 ? ", " : "", run->seen[idx].crashed ? "null" : value);
        }
        oc_put(out, "]\n");
        return;
    }
    oc_put(out, "\n");
    for (row = 0; row < rows; row++) {
        int col;
        oc_put(out, "%s- [", pad);
        for (col = 0; col < width; col++) {
            int idx = row * width + col;
            oc_output_text(run, value, sizeof(value), oc_output_of(run, idx, what, call), what);
            oc_put(out, "%s%s", col > 0 ? ", " : "", run->seen[idx].crashed ? "null" : value);
        }
        oc_put(out, "]\n");
    }
}

static void oc_sparse(const oc_run *run, oc_text *out, const char *pad, oc_output what, int call)
{
    int idx;
    char value[64];
    oc_put(out, "\n");
    for (idx = 0; idx < run->cells.count; idx++) {
        const int *cell = run->cells.index + idx * run->rank;
        int axis;
        if (run->seen[idx].crashed) {
            continue;
        }
        oc_output_text(run, value, sizeof(value), oc_output_of(run, idx, what, call), what);
        oc_put(out, "%s- { at: [", pad);
        for (axis = 0; axis < run->rank; axis++) {
            oc_put(out, "%s%d", axis > 0 ? ", " : "", cell[axis]);
        }
        oc_put(out, "], value: %s }\n", value);
    }
}

static void oc_tensor(const oc_run *run, oc_text *out, const char *pad, oc_output what, int call)
{
    if (run->full && run->rank <= 2) {
        oc_dense(run, out, pad, what, call);
    } else {
        oc_sparse(run, out, pad, what, call);
    }
}

/* The new `expect:` block of a function: oracle, a kept returns_in line, and
 * the recorded tensors. */
static void oc_expect_text(const oc_run *run, const oc_doc *doc, oc_text *out)
{
    const oc_node *expect = oc_get(run->spec, "expect");
    int range = oc_index_of(expect, "returns_in");
    int idx;
    oc_put(out, "    expect:\n");
    oc_put(out, "      oracle: recorded\n");
    if (range >= 0) {
        oc_put(out, "%s\n", doc->lines[expect->key_line[range]]);
    }
    if (run->fn->ret_kind != OC_VOID) {
        oc_put(out, "      returns:");
        oc_tensor(run, out, "        ", OC_OUT_RETURNS, 0);
    }
    if (run->call_count > 0) {
        oc_put(out, "      calls:\n");
        for (idx = 0; idx < run->call_count; idx++) {
            oc_put(out, "        %s:", run->call_names[idx]);
            oc_tensor(run, out, "          ", OC_OUT_CALLS, idx);
        }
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
        int begin = functions->key_line[idx];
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
        (void)begin;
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
        } else {
            fprintf(stderr, "usage: %s --suite FILE [--record] [--result FILE] [--no-fork] [--quiet]\n", argv[0]);
            return 2;
        }
    }
    if (suite == NULL) {
        fprintf(stderr, "usage: %s --suite FILE [--record] [--result FILE] [--no-fork] [--quiet]\n", argv[0]);
        return 2;
    }
    doc = oc_read_doc(suite);
    root = oc_parse_block(&doc, &at, 0, &last);
    functions = oc_get(root, "functions");
    max_node = oc_get(root, "max_cases");
    if (max_node != NULL) {
        max_cases = (int)oc_scalar(max_node, NULL, "max_cases");
    }
    if (functions == NULL || functions->type != Y_MAP) {
        oc_die("%s: no functions", suite);
    }
    runs = (oc_run *)oc_alloc(sizeof(oc_run) * (size_t)functions->count);
    oc_put(&json, "{\n  \"suite\": ");
    oc_json_string(&json, suite);
    oc_put(&json, ",\n  \"source\": ");
    oc_json_string(&json, oc_get(root, "suite") != NULL && oc_get(root, "suite")->type == Y_SCALAR ? oc_get(root, "suite")->text : "");
    oc_put(&json, ",\n  \"mode\": \"%s\",\n  \"functions\": [", record ? "record" : "check");
    for (idx = 0; idx < functions->count; idx++) {
        oc_run *run;
        const oc_node *spec = functions->items[idx];
        int cell;
        oc_text failures = { NULL, 0, 0 };
        oc_text cells_json = { NULL, 0, 0 };
        oc_text axes_json = { NULL, 0, 0 };
        const oc_node *oracle;
        if (oc_get(spec, "skipped") != NULL) {
            continue;
        }
        run = &runs[run_count++];
        run->name = functions->keys[idx];
        run->map_index = idx;
        run->spec = spec;
        run->fn = oc_find_function(run->name);
        if (run->fn == NULL) {
            oc_die("%s: no adapter for %s in the harness", suite, run->name);
        }
        oc_prepare(run, max_cases);
        run->seen = (oc_observed *)oc_alloc(sizeof(oc_observed) * (size_t)(run->cells.count > 0 ? run->cells.count : 1));
        for (cell = 0; cell < run->cells.count; cell++) {
            oc_arg args[OC_MAX_ARGS];
            oc_arguments(run, run->cells.index + cell * run->rank, args);
            oc_run_cell(run->fn, args, use_fork, &run->seen[cell]);
        }
        if (!record || oc_specified(spec)) {
            for (cell = 0; cell < run->cells.count; cell++) {
                oc_check(run, cell, oc_get(spec, "expect"), &failures, &cells_json, quiet);
            }
        } else {
            for (cell = 0; cell < run->cells.count; cell++) {
                if (run->seen[cell].crashed) {
                    run->crashed++;
                }
                oc_cell_json(run, cell, run->seen[cell].crashed ? 2 : 4, NULL, NULL, &cells_json);
            }
        }
        if (run->failed > 0 || run->crashed > 0) {
            bad = 1;
        }
        if (!quiet) {
            if (record && !oc_specified(spec)) {
                printf("%-24s %-8s %4d cells recorded, %d crashed%s\n", run->name, (oc_get(spec, "combine") != NULL ? oc_get(spec, "combine")->text : "each"), run->cells.count, run->crashed, run->dropped > 0 ? " (cells dropped by max_cases)" : "");
            } else {
                printf("%-24s %-8s %4d cells: %d passed, %d failed, %d crashed, %d unchecked\n", run->name, (oc_get(spec, "combine") != NULL ? oc_get(spec, "combine")->text : "each"), run->cells.count, run->passed, run->failed, run->crashed, run->unchecked);
            }
        }
        oc_put(&json, "%s\n    { \"name\": ", run_count > 1 ? "," : "");
        oc_json_string(&json, run->name);
        oracle = oc_get(oc_get(spec, "expect"), "oracle");
        oc_axes_json(run, &axes_json);
        oc_put(&json, ", \"line\": %d, \"combine\": \"%s\", \"oracle\": \"%s\", \"returns_void\": %s,",
               oc_get(spec, "line") != NULL ? (int)oc_scalar(oc_get(spec, "line"), NULL, run->name) : 0,
               oc_get(spec, "combine") != NULL ? oc_get(spec, "combine")->text : "each",
               oracle != NULL && oracle->type == Y_SCALAR ? oracle->text : "none",
               run->fn->ret_kind == OC_VOID ? "true" : "false");
        oc_put(&json, "\n      \"cells\": %d, \"passed\": %d, \"failed\": %d, \"crashed\": %d, \"unchecked\": %d, \"dropped\": %d,\n      \"axes\": %s,\n      \"calls\": [",
               run->cells.count, run->passed, run->failed, run->crashed, run->unchecked, run->dropped,
               axes_json.data != NULL ? axes_json.data : "[]");
        for (cell = 0; cell < run->call_count; cell++) {
            oc_put(&json, "%s", cell > 0 ? ", " : "");
            oc_json_string(&json, run->call_names[cell]);
        }
        oc_put(&json, "],\n      \"cell_list\": [%s%s],\n      \"failures\": [%s%s] }",
               cells_json.data != NULL ? cells_json.data : "", cells_json.len > 0 ? "\n      " : "",
               failures.data != NULL ? failures.data : "", failures.len > 0 ? "\n      " : "");
        free(failures.data);
        free(cells_json.data);
        free(axes_json.data);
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
