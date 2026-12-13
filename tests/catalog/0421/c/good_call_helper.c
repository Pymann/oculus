#include <errno.h>
#include <stdlib.h>

static int consumed_all(const char *start, const char *end)
{
    return (end != start) && (*end == '\0');
}

int helper_count(const char *text, unsigned long *count)
{
    char *end = NULL;
    errno = 0;
    *count = strtoul(text, &end, 10);
    return ((errno == 0) && (consumed_all(text, end) != 0)) ? 0 : -1;
}
