#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

/* saving errno into a local right after the call counts as reading it */
int saved_show(const char *text)
{
    long value;
    int error;
    errno = 0;
    value = strtol(text, NULL, 10);
    error = errno;
    (void)printf("value: %ld\n", value);
    return error == 0;
}
