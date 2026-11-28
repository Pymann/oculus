#include <errno.h>
#include <limits.h>
#include <stdlib.h>

static int port_of(const char *text, int *port)
{
    char *end = NULL;
    int result = 0;
    errno = 0;
    const long value = strtol(text, &end, 10);
    if ((errno == 0) && (end != text) && (*end == '\0') && (value >= 0) && (value <= 65535)) {
        *port = (int)value;
        result = 1;
    }
    return result;
}
