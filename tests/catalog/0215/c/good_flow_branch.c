#include <errno.h>
#include <stdlib.h>

long branch_value(const char *text, int strict)
{
    long value;
    errno = 0;
    value = strtol(text, NULL, 10);
    if (errno == ERANGE) {
        return (strict != 0) ? -1 : 0;
    }
    return value;
}
