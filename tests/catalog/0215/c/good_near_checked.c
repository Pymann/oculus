#include <errno.h>
#include <stdlib.h>

/* the end pointer and errno are both examined */
int checked_size(const char *text, unsigned long *out)
{
    char *end = NULL;
    errno = 0;
    *out = strtoul(text, &end, 10);
    return (end != text) && (*end == '\0') && (errno != ERANGE);
}
