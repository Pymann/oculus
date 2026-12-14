#include <errno.h>
#include <stdlib.h>

int switch_parse(char kind, const char *text, long *out)
{
    errno = 0;
    switch (kind) {
    case 'i':
        *out = strtol(text, NULL, 10);
        break;
    case 'u':
        *out = (long)strtoul(text, NULL, 10);
        break;
    default:
        return 0;
    }
    return errno != ERANGE;
}
