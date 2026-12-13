#include <stdarg.h>
#include <stddef.h>

void uchar_collect(unsigned char *out, size_t count, ...)
{
    va_list args;
    va_start(args, count);
    for (size_t index = 0; index < count; ++index) {
        out[index] = va_arg(args, unsigned char);
    }
    va_end(args);
}
