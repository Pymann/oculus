#include <stdarg.h>

int short_first(int count, ...)
{
    va_list args;
    va_start(args, count);
    short value = va_arg(args, short);
    va_end(args);
    return value;
}
