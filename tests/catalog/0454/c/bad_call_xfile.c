#include <stdarg.h>

int xfile_consume(va_list list);

int xfile_twice(int count, ...)
{
    va_list args;
    va_start(args, count);
    int first = xfile_consume(args);
    int next = va_arg(args, int);
    va_end(args);
    return first + next;
}
