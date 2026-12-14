#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int early_number(const char *text, double *out)
{
    char *end = NULL;
    errno = 0;
    *out = strtod(text, &end);
    if (end == text) {
        (void)fputs("no number\n", stderr);
        return (errno == 0) ? -1 : -2;
    }
    return (errno == ERANGE) ? -3 : 0;
}
