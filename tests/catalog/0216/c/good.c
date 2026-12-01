#include <errno.h>
#include <stdlib.h>

int parse(const char *text, long *value)
{
    int error;
    errno = 0;
    *value = strtol(text, NULL, 10);
    error = errno;
    return error == 0;
}
