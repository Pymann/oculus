#include <ctype.h>

char xfile_first(const char *text);

char xfile_last(const char *text, int length)
{
    return text[length - 1];
}

int xfile_starts_alpha(const char *text)
{
    return isalpha(xfile_first(text));
}
