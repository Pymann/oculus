#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

long assign_value(const char *text)
{
    long value;
    (void)printf("reading %s\n", text);
    errno = 0;
    value = strtol(text, NULL, 10);
    if (errno == ERANGE) {
        value = 0;
    }
    return value;
}
