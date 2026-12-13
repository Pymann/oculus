#include <stdarg.h>

int branch_first(int count, ...)
{
    va_list args;
    if (count > 0) {
        va_start(args, count);
    }
    int value = va_arg(args, int);
    if (count > 0) {
        va_end(args);
    }
    return value;
}
