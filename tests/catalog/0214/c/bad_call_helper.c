#include <errno.h>
#include <stdlib.h>

static long to_long(const char *text)
{
    return strtol(text, NULL, 10);
}

/* the caller tests errno, but nobody cleared it before the conversion */
int helper_read(const char *text, long *out)
{
    *out = to_long(text);
    return errno == 0;
}
