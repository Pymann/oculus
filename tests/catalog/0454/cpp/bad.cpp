#include <cstdarg>

int sum_after_end(int count, ...)
{
    std::va_list args;
    va_start(args, count);
    int first = va_arg(args, int);
    va_end(args);
    return first + va_arg(args, int);
}
