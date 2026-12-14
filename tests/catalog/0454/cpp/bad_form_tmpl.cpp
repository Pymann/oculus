#include <cstdarg>

template <typename T>
static T tmpl_take(std::va_list list)
{
    return va_arg(list, T);
}

long tmpl_pair(int count, ...)
{
    std::va_list args;
    va_start(args, count);
    long first = tmpl_take<long>(args);
    long second = va_arg(args, long);
    va_end(args);
    return first + second;
}
