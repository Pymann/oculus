#include <stdarg.h>

int goto_first(int count, ...)
{
    va_list args;
    if (count < 0) {
        goto read;
    }
    va_start(args, count);
read:
    {
        int value = va_arg(args, int);
        va_end(args);
        return value;
    }
}
