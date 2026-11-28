#include <errno.h>
#include <stdlib.h>

static long parse(const char *text)
{
    const int saved = errno;
    char *end = NULL;
    errno = 0;
    long value = strtol(text, &end, 10);
    if ((errno != 0) || (end == text)) {
        value = 0;
    } else {
        errno = saved;   /* restore the caller's value */
    }
    return value;
}
