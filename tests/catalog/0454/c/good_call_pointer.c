#include <stdarg.h>

static int pointer_take(va_list *list)
{
    return va_arg(*list, int);
}

static int pointer_pair(int count, ...)
{
    va_list args;
    va_start(args, count);
    int first = pointer_take(&args);
    int second = va_arg(args, int);
    va_end(args);
    return first + second;
}
