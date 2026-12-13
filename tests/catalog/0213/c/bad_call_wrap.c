#include <stdio.h>

static char next_char(FILE *stream)
{
    return (char)fgetc(stream);
}

int wrap_first_digit(FILE *stream)
{
    char item = next_char(stream);
    while ((item != EOF) && ((item < '0') || (item > '9'))) {
        item = next_char(stream);
    }
    return item;
}
