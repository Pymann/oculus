#include <stdlib.h>

int noerrno_size(const char *text, unsigned long *size)
{
    char *end = NULL;
    *size = strtoul(text, &end, 10);
    return ((end != text) && (*end == '\0')) ? 0 : -1;
}
