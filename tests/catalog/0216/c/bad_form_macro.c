#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#define TRACE(text) (void)fputs((text), stderr)

int macro_read(const char *text, unsigned long *out)
{
    errno = 0;
    *out = strtoul(text, NULL, 10);
    TRACE("parsed\n");
    return (errno == ERANGE) ? -1 : 0;
}
