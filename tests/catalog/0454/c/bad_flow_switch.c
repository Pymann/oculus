#include <stdarg.h>

int switch_pick(int mode, ...)
{
    va_list args;
    int value = 0;
    va_start(args, mode);
    switch (mode) {
    case 0:
        va_end(args);
        /* falls through */
    case 1:
        value = va_arg(args, int);
        break;
    default:
        break;
    }
    if (mode != 0) {
        va_end(args);
    }
    return value;
}
