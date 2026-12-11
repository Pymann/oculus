/* Oculus test runtime: the interface between a generated harness and the fixed
 * runtime (oc_testrt.c).  See doc/testgen.md.
 *
 * `oculus testgen` writes one harness per unit (<stem>_harness.c).  It includes
 * the unit's source, defines a stub for every function the unit calls without
 * defining it, and one adapter per function under test.  The adapter knows the
 * C types of the function; the runtime only sees the tables below.  The runtime
 * reads the YAML suite, expands each function's parameter matrix into cells,
 * runs every cell through the adapter (on POSIX hosts in a child process of its
 * own) and compares the outputs with the expectation tensors of the suite.
 *
 * This file is part of Oculus and copied next to the generated harness. */
#ifndef OC_TESTRT_H
#define OC_TESTRT_H

#define OC_MAX_ITEMS 64
#define OC_MAX_ARGS 16
#define OC_MAX_STUBS 32

typedef enum {
    OC_INT,     /* signed integer of `width` bits */
    OC_UINT,    /* unsigned integer of `width` bits */
    OC_BOOL,
    OC_ENUM,    /* values by name from `symbols` */
    OC_BUFFER,  /* pointer to integer elements of `width` bits */
    OC_LENGTH,  /* the element count of the buffer parameter `length_of` */
    OC_VOID
} oc_kind;

typedef struct {
    const char *name;
    long long value;
} oc_symbol;

typedef struct {
    const char *name;
    oc_kind kind;
    int width;
    const oc_symbol *symbols; /* OC_ENUM: ends with a null name */
    int length_of;            /* OC_LENGTH: index of the buffer parameter */
} oc_param;

typedef struct {
    int is_null;
    int count;
    long long items[OC_MAX_ITEMS];
} oc_buffer;

typedef struct {
    long long value;
    oc_buffer buffer;
} oc_arg;

typedef struct {
    long long value; /* the return value of the function */
} oc_out;

typedef void (*oc_adapter)(const oc_arg *arg, oc_out *out);

typedef struct {
    const char *name;
    oc_adapter run;
    oc_kind ret_kind;
    int ret_width;
    const oc_symbol *ret_symbols;
    int param_count;
    const oc_param *params;
} oc_function;

/* A stub: what it returns in the current cell, and how often it was called. */
typedef struct {
    const char *name;
    oc_kind ret_kind;
    int ret_width;
    const oc_symbol *ret_symbols;
    long long value;
    long calls;
} oc_stub;

/* Defined by the generated harness; both lists end with a null name/pointer. */
extern const oc_function oc_functions[];
extern oc_stub *const oc_stubs[];

/* Called by every stub: counts the call and gives the value of the cell. */
long long oc_stub_enter(oc_stub *stub);

#endif
