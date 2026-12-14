#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>

int fptr_set_level(int level)
{
    int (*put)(char *) = putenv;
    char entry[24];
    (void)snprintf(entry, sizeof entry, "LOG_LEVEL=%d", level);
    return put(entry);
}
