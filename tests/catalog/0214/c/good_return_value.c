#include <stdio.h>
#include <stdlib.h>

/* errno is not looked at: nothing to reset */
long position(FILE *stream)
{
    return ftell(stream);
}

long number(const char *text)
{
    return strtol(text, NULL, 10);
}
