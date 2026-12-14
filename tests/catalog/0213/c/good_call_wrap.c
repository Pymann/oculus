#include <stdio.h>

static int next_char(FILE *stream)
{
    return fgetc(stream);
}

static int first_digit(FILE *stream)
{
    int item = next_char(stream);
    while ((item != EOF) && ((item < '0') || (item > '9'))) {
        item = next_char(stream);
    }
    return item;
}
