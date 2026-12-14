#include <stdarg.h>
#include <stdio.h>

int wrap_log(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    (void)vprintf(format, args);
    int code = va_arg(args, int);
    va_end(args);
    return code;
}
