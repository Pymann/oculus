#include <stdarg.h>

static long long wide_sum(int count, ...)
{
    va_list args;
    long long total = 0;
    va_start(args, count);
    total += va_arg(args, long);
    total += va_arg(args, long long);
    total += (long long)va_arg(args, unsigned int);
    va_end(args);
    return total;
}
