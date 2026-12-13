#include <errno.h>
#include <stdlib.h>

static long to_long(const char *text)
{
    errno = 0;
    return strtol(text, NULL, 10);
}

long helper_sum(const char *left, const char *right)
{
    return to_long(left) + to_long(right);
}
