#include <stdarg.h>

static float double_first(int count, ...)
{
    va_list args;
    va_start(args, count);
    float value = (float)va_arg(args, double);
    va_end(args);
    return value;
}
