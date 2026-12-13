#include <errno.h>
#include <stdlib.h>

/* only the strict mode looks at errno */
long branch_value(const char *text, int strict)
{
    long value;
    errno = 0;
    value = strtol(text, NULL, 10);
    if (strict != 0) {
        if (errno == ERANGE) {
            return -1;
        }
    }
    return value;
}
