#include <stdarg.h>

static int corr_first(int count, ...)
{
    va_list args;
    int value = 0;
    if (count > 0) {
        va_start(args, count);
    }
    if (count > 0) {
        value = va_arg(args, int);
        va_end(args);
    }
    return value;
}
