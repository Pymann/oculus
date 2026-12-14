#include <stdarg.h>

int line_first(int count, ...)
{
    va_list args;
    int value = va_arg(args, int);
    va_start(args, count);
    va_end(args);
    return value;
}
