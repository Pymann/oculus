#include <stdarg.h>

int alias_peek(int count, ...)
{
    va_list args;
    va_list again;
    va_start(args, count);
    va_copy(again, args);
    va_end(again);
    int value = va_arg(again, int);
    va_end(args);
    return value;
}
