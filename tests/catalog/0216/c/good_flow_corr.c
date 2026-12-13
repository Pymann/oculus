#include <errno.h>
#include <stdlib.h>

long corr_value(const char *text, int parse, int *failed)
{
    long value = 0;
    if (parse != 0) {
        errno = 0;
        value = strtol(text, NULL, 10);
    }
    *failed = (parse != 0) && (errno == ERANGE);
    return value;
}
