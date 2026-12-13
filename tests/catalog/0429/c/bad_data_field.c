#include <stdarg.h>

struct field_color {
    unsigned char red;
    unsigned char green;
};

struct field_color field_make_color(int count, ...)
{
    struct field_color color;
    va_list args;
    va_start(args, count);
    color.red = va_arg(args, unsigned char);
    color.green = va_arg(args, unsigned char);
    va_end(args);
    return color;
}
