#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int saved_parse(const char *text, double *out)
{
    int error;
    errno = 0;
    *out = strtod(text, NULL);
    error = errno;
    (void)printf("parsed %s\n", text);
    return (error == ERANGE) ? -1 : 0;
}
