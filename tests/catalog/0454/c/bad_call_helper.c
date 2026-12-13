#include <stdarg.h>

static int helper_take(va_list list)
{
    return va_arg(list, int);
}

int helper_pair(int count, ...)
{
    va_list args;
    va_start(args, count);
    int first = helper_take(args);
    int second = va_arg(args, int);
    va_end(args);
    return first + second;
}
