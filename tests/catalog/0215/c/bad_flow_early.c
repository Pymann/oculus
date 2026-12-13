#include <errno.h>
#include <stdlib.h>

/* the quick path returns before errno is looked at */
int early_count(const char *text, int quick, unsigned long *out)
{
    errno = 0;
    *out = strtoul(text, NULL, 10);
    if (quick != 0) {
        return 1;
    }
    return errno == 0;
}
