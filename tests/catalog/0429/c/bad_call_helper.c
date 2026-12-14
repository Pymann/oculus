#include <stdarg.h>

static short helper_next_short(va_list *list)
{
    return va_arg(*list, short);
}

int helper_sum_shorts(int count, ...)
{
    va_list args;
    int sum = 0;
    va_start(args, count);
    while (count-- > 0) {
        sum += helper_next_short(&args);
    }
    va_end(args);
    return sum;
}
