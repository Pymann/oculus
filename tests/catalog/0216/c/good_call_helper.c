#include <errno.h>
#include <stdlib.h>

static unsigned long read_count(const char *text)
{
    errno = 0;
    return strtoul(text, NULL, 10);
}

int helper_count(const char *text, unsigned long *out)
{
    *out = read_count(text);
    return (errno == ERANGE) ? -1 : 0;
}
