#include <errno.h>
#include <stdlib.h>

static int checked_long(const char *text, long *out)
{
    errno = 0;
    *out = strtol(text, NULL, 10);
    return errno == 0;
}

int helper_sum(const char *left, const char *right, long *sum)
{
    long a;
    long b;
    if (!checked_long(left, &a) || !checked_long(right, &b)) {
        return 0;
    }
    *sum = a + b;
    return 1;
}
