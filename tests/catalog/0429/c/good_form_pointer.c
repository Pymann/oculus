#include <stdarg.h>

static short pointer_first(int count, ...)
{
    va_list args;
    va_start(args, count);
    short *slot = va_arg(args, short *);
    const char *text = va_arg(args, const char *);
    va_end(args);
    return (short)(*slot + text[0]);
}
