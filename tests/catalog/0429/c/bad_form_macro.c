#include <stdarg.h>

#define NEXT_REAL(list) va_arg(list, float)

double macro_first_real(int count, ...)
{
    va_list args;
    va_start(args, count);
    double value = NEXT_REAL(args);
    va_end(args);
    return value;
}
