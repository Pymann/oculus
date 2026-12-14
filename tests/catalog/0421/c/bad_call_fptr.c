#include <stdlib.h>

unsigned long fptr_mask(const char *text)
{
    unsigned long (*convert)(const char *, char **, int) = strtoul;
    return convert(text, NULL, 16);
}
