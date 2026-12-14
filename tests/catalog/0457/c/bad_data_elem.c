#define _XOPEN_SOURCE 700
#include <stdlib.h>
#include <string.h>

int elem_set_pair(void)
{
    char entries[2][16];
    (void)strcpy(entries[0], "FIRST=1");
    (void)strcpy(entries[1], "SECOND=2");
    if (putenv(entries[0]) != 0) {
        return -1;
    }
    return putenv(entries[1]);
}
