#include <stddef.h>

#define DECLARE_COUNTER(name) static int name = 0
#define DECLARE(T, name) T name
#define RETURN_IF_NULL(p) if ((p) == NULL) { return -1; }
#define NOTHING(x)
#define IS_0_EQ_0(...) ,
#define FORWARD(...) __VA_ARGS__
#define UNUSED(x) (void)(x)
#define CAST_TO(T, x) ((T)(x))
#define APPLY(f, x) f(x)
#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))
#define TWICE(m, x) m(m(x))
#define LIKELY(x) (x)
#define SET(a, b) a = b
#define CHECK(c, m) ((c) ? 0 : report(m))
#define BIT(n) (1u << (n))

int report(const char *message);

DECLARE_COUNTER(hits);

static int twice(int value)
{
    return 2 * value;
}

int run(int *p)
{
    int items[4] = { 0 };
    DECLARE(int, local) = 1;
    RETURN_IF_NULL(p);
    NOTHING(*p);
    UNUSED(local);
    TWICE(NOTHING, *p);
    SET(local, 2);
    switch (*p) {
    case BIT(1):
        break;
    default:
        break;
    }
    if (LIKELY(local > 0)) local += CHECK(local, "negative");
    return CAST_TO(int, 2.5) + APPLY(twice, *p) + (int)ARRAY_LEN(items) + hits + FORWARD(1);
}
