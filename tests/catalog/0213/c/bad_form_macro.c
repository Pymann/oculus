#include <stdio.h>

#define AT_END(c) ((c) == EOF)

int macro_skip_line(FILE *stream)
{
    char item = (char)getc(stream);
    while (!AT_END(item) && (item != '\n')) {
        item = (char)getc(stream);
    }
    return item;
}
