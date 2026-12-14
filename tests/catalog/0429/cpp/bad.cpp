#include <cstdarg>

bool first_flag(int count, ...)
{
    std::va_list args;
    va_start(args, count);
    bool flag = va_arg(args, bool);
    va_end(args);
    return flag;
}
