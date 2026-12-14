#include <errno.h>
#include <stdlib.h>

typedef unsigned long (*converter)(const char *, char **, int);

unsigned long fptr_value(const char *text, int hex)
{
    converter convert = strtoul;
    errno = 0;
    return convert(text, NULL, (hex != 0) ? 16 : 10);
}
