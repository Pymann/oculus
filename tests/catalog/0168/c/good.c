#include <errno.h>
#include <limits.h>
#include <stdlib.h>

static int port(const char *text, int *value)
{
    int result = -1;
    char *end = NULL;
    errno = 0;
    const long parsed = strtol(text, &end, 10);
    if ((errno == 0) && (end != text) && (*end == '\0') && (parsed >= 0) && (parsed <= 65535)) {
        *value = (int)parsed;
        result = 0;
    }
    return result;
}
