#include <stdarg.h>

struct field_cursor {
    va_list list;
    int left;
};

int field_last(int count, ...)
{
    struct field_cursor cursor;
    cursor.left = count;
    va_start(cursor.list, count);
    va_end(cursor.list);
    return va_arg(cursor.list, int);
}
