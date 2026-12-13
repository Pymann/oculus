#include <stdarg.h>

static unsigned char helper_next_byte(va_list *list)
{
    return (unsigned char)va_arg(*list, int);
}

static int helper_sum_bytes(int count, ...)
{
    va_list args;
    int sum = 0;
    va_start(args, count);
    while (count-- > 0) {
        sum += helper_next_byte(&args);
    }
    va_end(args);
    return sum;
}
