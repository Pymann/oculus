#include <stdio.h>

static int at_end(char value)
{
    return value == EOF;
}

int helper_drain(FILE *stream)
{
    int count = 0;
    while (!at_end((char)getc(stream))) {
        count++;
    }
    return count;
}
