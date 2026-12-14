#include <errno.h>
#include <stdlib.h>

/* reset only when the base is decimal */
long branch_number(const char *text, int hex)
{
    long value;
    if (hex == 0) {
        errno = 0;
    }
    value = strtol(text, NULL, (hex != 0) ? 16 : 10);
    if (errno == ERANGE) {
        return -1;
    }
    return value;
}
