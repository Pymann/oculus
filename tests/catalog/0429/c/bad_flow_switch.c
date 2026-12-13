#include <stdarg.h>
#include <stdio.h>

void switch_print(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    for (; *format != '\0'; ++format) {
        switch (*format) {
        case 'c':
            (void)putchar(va_arg(args, char));
            break;
        case 'd':
            (void)printf("%d", va_arg(args, int));
            break;
        default:
            break;
        }
    }
    va_end(args);
}
