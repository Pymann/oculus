#include <cstdarg>

template <typename T>
T tmpl_next(std::va_list &args)
{
    return va_arg(args, T);
}

char tmpl_first_char(int count, ...)
{
    std::va_list args;
    va_start(args, count);
    char value = tmpl_next<char>(args);
    va_end(args);
    return value;
}
