#include <stdarg.h>
#include <stdio.h>

static int copy_log(const char *format, ...)
{
    va_list args;
    va_list for_print;
    va_start(args, format);
    va_copy(for_print, args);
    (void)vprintf(format, for_print);
    va_end(for_print);
    int code = va_arg(args, int);
    va_end(args);
    return code;
}
