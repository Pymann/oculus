#include <errno.h>
#include <stdlib.h>

int branch_number(const char *text, int is_signed, long long *out)
{
    errno = 0;
    if (is_signed != 0) {
        *out = strtoll(text, NULL, 10);
    } else {
        *out = (long long)strtoull(text, NULL, 10);
    }
    return (errno == ERANGE) ? -1 : 0;
}
