#include <stdarg.h>

struct struct_pair {
    char first;
    char second;
};

static char struct_first(int count, ...)
{
    va_list args;
    va_start(args, count);
    struct struct_pair pair = va_arg(args, struct struct_pair);
    va_end(args);
    return pair.first;
}
