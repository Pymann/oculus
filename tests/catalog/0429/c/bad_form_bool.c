#include <stdarg.h>
#include <stdbool.h>

bool bool_any(int count, ...)
{
    va_list args;
    bool found = false;
    va_start(args, count);
    while (count-- > 0) {
        if (va_arg(args, bool)) {
            found = true;
        }
    }
    va_end(args);
    return found;
}
