#include <errno.h>
#include <stdlib.h>

/* errno is reset exactly on the path on which it is tested */
long corr_number(const char *text, int strict)
{
    long value;
    if (strict != 0) {
        errno = 0;
    }
    value = strtol(text, NULL, 10);
    if ((strict != 0) && (errno == ERANGE)) {
        return -1;
    }
    return value;
}
