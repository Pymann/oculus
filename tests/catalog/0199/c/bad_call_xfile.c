#include <ctype.h>

char xfile_last(const char *text, int length);

char xfile_first(const char *text)
{
    return text[0];
}

int xfile_ends_digit(const char *text, int length)
{
    return isdigit(xfile_last(text, length));
}
