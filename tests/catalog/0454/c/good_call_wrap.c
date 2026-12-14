#include <stdarg.h>
#include <stdio.h>

static void helper_print(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    (void)vprintf(format, args);
    va_end(args);
}
