#include <stdarg.h>

int loop_sum(int count, ...)
{
    va_list args;
    int sum = 0;
    va_start(args, count);
    for (int index = 0; index < count; ++index) {
        sum += va_arg(args, int);
        va_end(args);
    }
    return sum;
}
