#include <stdarg.h>

double branch_value(int is_real, ...)
{
    va_list args;
    double result;
    va_start(args, is_real);
    if (is_real) {
        result = va_arg(args, float);
    } else {
        result = va_arg(args, int);
    }
    va_end(args);
    return result;
}
