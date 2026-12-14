#include <stdarg.h>

int xfile_consume(va_list list)
{
    return va_arg(list, int);
}
