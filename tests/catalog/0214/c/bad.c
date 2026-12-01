#include <errno.h>
#include <stdlib.h>

long parse(const char *text)
{
    long value = strtol(text, NULL, 10);
    if (errno == ERANGE) {
        return 0;
    }
    return value;
}
