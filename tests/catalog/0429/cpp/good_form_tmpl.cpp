#include <cstdarg>

template <typename T>
static T tmpl_next_wide(std::va_list &args)
{
    return va_arg(args, T);
}

long tmpl_first_long(int count, ...)
{
    std::va_list args;
    va_start(args, count);
    long value = tmpl_next_wide<long>(args);
    va_end(args);
    return value;
}
