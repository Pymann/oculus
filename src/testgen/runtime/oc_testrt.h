/* Oculus test runtime: the interface between a generated harness and the fixed
 * runtime (oc_testrt.c).  See doc/testgen.md.
 *
 * `oculus testgen` writes one harness per unit (<stem>_harness.c or .cpp).  It
 * includes the unit's source, defines a stub for every function the unit calls
 * without defining it, and one adapter per function under test.  The adapter
 * knows the C types of the function; the runtime only sees the tables below.
 *
 * Every input is a scalar leaf (a parameter, a field of a struct parameter, a
 * global variable, the null-or-object choice of a pointer) and every output is a
 * scalar too (the return value or one of its fields, what an out parameter or a
 * pointed-to struct holds after the call, a global variable).  The runtime reads
 * the YAML suite, expands each function's parameter matrix into cells, runs
 * every cell through the adapter (on POSIX hosts in a child process of its own)
 * and compares the outputs with the expectation tensors of the suite.
 *
 * This file is part of Oculus and copied next to the generated harness. */
#ifndef OC_TESTRT_H
#define OC_TESTRT_H

#ifdef __cplusplus
extern "C" {
#endif

#define OC_MAX_ITEMS 64
#define OC_MAX_ARGS 32
#define OC_MAX_OUTPUTS 32
#define OC_MAX_STUBS 32
#define OC_MAX_TEXT 256
#define OC_MAX_CALLS 8      /* stub calls whose arguments are recorded */
#define OC_MAX_STUB_ARGS 6  /* recorded arguments of one stub */

typedef enum {
    OC_INT,     /* signed integer of `width` bits */
    OC_UINT,    /* unsigned integer of `width` bits */
    OC_BOOL,
    OC_ENUM,    /* values by name from `symbols` */
    OC_BUFFER,  /* pointer to integer elements of `width` bits */
    OC_LENGTH,  /* the element count of the buffer parameter `length_of` */
    OC_VOID,
    OC_FLOAT,   /* floating point of `width` bits (32, 64, or more) */
    OC_STRING,  /* char string, or null */
    OC_POINTER  /* 0: the object (or stub function), 1: a null pointer */
} oc_kind;

/* Where a leaf's values come from in the suite. */
typedef enum {
    OC_IN_PARAMS,   /* `params:` */
    OC_IN_GLOBALS   /* `globals:` */
} oc_section;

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
    oc_section section;
} oc_param;

typedef struct {
    int is_null;
    int count;
    long long items[OC_MAX_ITEMS];
} oc_buffer;

/* The value of one leaf in the current cell; which member counts depends on
 * the leaf's kind. */
typedef struct {
    long long value;      /* integers, bool, enum, OC_POINTER */
    double real;          /* OC_FLOAT */
    const char *text;     /* OC_STRING, may be null */
    oc_buffer buffer;     /* OC_BUFFER */
} oc_arg;

/* One output of a function: `returns` for the return value, `returns.f` for a
 * field of a returned struct, `p` or `p.f` for what a pointer parameter points
 * to after the call, the name of a global variable. */
typedef struct {
    const char *name;
    oc_kind kind;
    int width;
    const oc_symbol *symbols;
} oc_output;

/* What the adapter observed: one value per output.  OC_FLOAT outputs hold the
 * bits of a double (oc_bits); OC_STRING outputs their text (oc_out_text, at
 * most OC_MAX_TEXT_OUT - 1 bytes). */
#define OC_MAX_TEXT_OUT 128
typedef struct {
    long long values[OC_MAX_OUTPUTS];
    char texts[OC_MAX_OUTPUTS][OC_MAX_TEXT_OUT];
} oc_out;

void oc_out_text(oc_out *out, int idx, const char *text);

/* The zeroed memory behind a void pointer or the first pointer of a T **. */
typedef struct {
    long double cells[64];
} oc_blob;

typedef void (*oc_adapter)(const oc_arg *arg, oc_out *out);

typedef struct {
    const char *name;
    oc_adapter run;
    int param_count;
    const oc_param *params;
    int output_count;
    const oc_output *outputs;
} oc_function;

/* A stub: what it returns in the current cell, and how often it was called.
 * OC_FLOAT stubs keep the bits of a double in `value`.  `args` are the
 * arguments the stub records on each call (oc_stub_arg): scalars by value,
 * pointers as OC_POINTER (0 object, 1 null). */
typedef struct {
    const char *name;
    oc_kind ret_kind;
    int ret_width;
    const oc_symbol *ret_symbols;
    int arg_count;
    const oc_output *args;
    long long value;
    long calls;
} oc_stub;

/* Defined by the generated harness; both lists end with a null name/pointer. */
extern const oc_function oc_functions[];
extern oc_stub *const oc_stubs[];

/* The names of a pointer output: object (0) and NULL (1). */
extern const oc_symbol oc_pointer_symbols[];

/* Called by a stub before oc_stub_enter, once per recorded argument: keeps
 * the value of argument `idx` (an index in `args`) of the current call. */
void oc_stub_arg(oc_stub *stub, int idx, long long value);
/* Called by every stub: counts the call and gives the value of the cell (with
 * a `sequence` axis, the value for this call). */
long long oc_stub_enter(oc_stub *stub);
/* The same for a stub returning floating point. */
double oc_stub_enter_real(oc_stub *stub);

/* Called by the adapter right before (1) and after (0) the call under test:
 * the memory mode (oc_memrt.c, --memory) counts what the call allocates. */
void oc_mem_call(int in_call);
/* Called by the adapter with a returned pointer: the caller owns that block. */
void oc_mem_keep(const void *ptr);

/* 256 zeroed bytes of the runtime: the value a seed call stores
 * (src/testgen/seed_calls.aiml). */
void *oc_seed_bytes(void);

/* A double as the bits kept in a long long, and back. */
long long oc_bits(double value);
double oc_real(long long bits);

#ifdef __cplusplus
}

/* Lambdas (doc/testgen.md section 4.3).  The harness includes a copy of the
 * unit in which `oc_lambda_keep<N>() *` is written before lambda N: the first
 * closure the unit makes there is kept (when it can be copied), and its type
 * becomes known to the adapter through the friend oc_lambda_type, which
 * oc_lambda_seen defines when the keep call is compiled.  OC_LAMBDA(N) is a
 * pointer to the kept closure, 0 before one was made; OC_LAMBDA_TYPE(N) its
 * type. */
#include <stdlib.h>
#include <string>
#include <type_traits>
#include <utility>

/* A subclass object as its class: null when the subclass does not derive from
 * it publicly (the generator does not see the access of a base). */
template <class B, class D> B *oc_upcast_to(D *object, std::true_type) { return object; }
template <class B, class D> B *oc_upcast_to(D *, std::false_type) { return 0; }
template <class B, class D> B *oc_upcast(D *object)
{
    return oc_upcast_to<B>(object, typename std::is_convertible<D *, B *>::type());
}

/* An object made from a text by the class's text factory `make`
 * (src/testgen/text_factory.aiml): value-initialised for a null text, or when
 * the factory throws. */
template <class T, class F> T oc_from_text(const char *text, F make)
{
    if (text == 0) {
        return T();
    }
    try {
        return make(std::string(text));
    } catch (...) {
        return T();
    }
}

/* A private or protected method: the harness declares a tag struct with the
 * method's pointer type and the friend oc_open, and explicitly instantiates
 * oc_opener with the method (the access of a name in an explicit
 * instantiation is not checked); oc_open(tag) then returns the pointer. */
template <class Tag, typename Tag::type Member> struct oc_opener {
    friend typename Tag::type oc_open(Tag) { return Member; }
};

/* The same for a member whose type cannot be spelled outside its class (a
 * private nested enum): the tag declares `friend auto oc_open(tag);` and the
 * explicit instantiation of oc_opener_auto defines it. */
#if __cplusplus >= 201703L
template <class Tag, auto Member> struct oc_opener_auto {
    friend auto oc_open(Tag) { return Member; }
};
#endif

#define OC_LAMBDA_NOT_MADE 125 /* exit code: these values did not make the lambda */

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wnon-template-friend"
#endif
template <long long Id> struct oc_lambda_tag {
    friend auto oc_lambda_type(oc_lambda_tag<Id>);
};
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
template <long long Id, class T> struct oc_lambda_seen {
    friend auto oc_lambda_type(oc_lambda_tag<Id>) { return (T *)0; }
};
/* `visit`, when set, is called with the closure where it is made (a lambda
 * that captures by reference); the keep call then throws oc_lambda_done to
 * leave the enclosing function. */
struct oc_lambda_done {};
template <long long Id> struct oc_lambda_slot {
    static void *object;
    static void (*visit)(void *closure, void *context);
    static void *context;
};
template <long long Id> void *oc_lambda_slot<Id>::object = 0;
template <long long Id> void (*oc_lambda_slot<Id>::visit)(void *, void *) = 0;
template <long long Id> void *oc_lambda_slot<Id>::context = 0;
template <long long Id, class T> void oc_lambda_put(const T &closure, std::true_type)
{
    if (oc_lambda_slot<Id>::object == 0) {
        oc_lambda_slot<Id>::object = new T(closure);
    }
}
template <long long Id, class T> void oc_lambda_put(const T &, std::false_type) {}
template <long long Id> struct oc_lambda_keep {
    /* the default argument instantiates oc_lambda_seen where the call is */
    template <class L, class T = typename std::decay<L>::type, int = sizeof(oc_lambda_seen<Id, T>)>
    T operator*(L &&closure) const
    {
        oc_lambda_put<Id, T>(closure, typename std::is_copy_constructible<T>::type());
        if (oc_lambda_slot<Id>::visit != 0) {
            void (*visit)(void *, void *) = oc_lambda_slot<Id>::visit;
            oc_lambda_slot<Id>::visit = 0;
            visit(const_cast<void *>(static_cast<const void *>(&closure)), oc_lambda_slot<Id>::context);
            throw oc_lambda_done();
        }
        return std::forward<L>(closure);
    }
};
#define OC_LAMBDA_TYPE(Id) typename std::remove_pointer<decltype(oc_lambda_type(oc_lambda_tag<Id>{}))>::type
#define OC_LAMBDA(Id) ((OC_LAMBDA_TYPE(Id) *)oc_lambda_slot<Id>::object)
#endif

#endif
