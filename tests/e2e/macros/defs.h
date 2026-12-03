#define LIMIT 10
#define TWICE(x) ((x) * 2)
#define NAME(a) #a
#define GLUE(a, b) a ## b
#define LOG(fmt, ...) printf(fmt, __VA_ARGS__)
#define LONG(a) \
    ((a) + LIMIT)
#define SELF SELF + 1
