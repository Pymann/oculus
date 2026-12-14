#include <stdarg.h>

double float_sum(int count, ...)
{
    va_list args;
    double total = 0.0;
    va_start(args, count);
    for (int index = 0; index < count; ++index) {
        total += va_arg(args, float);
    }
    va_end(args);
    return total;
}
