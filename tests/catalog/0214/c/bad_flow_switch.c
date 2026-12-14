#include <errno.h>
#include <stdlib.h>

/* only the signed case resets errno */
int switch_read(char kind, const char *text, long *out)
{
    switch (kind) {
    case 'i':
        errno = 0;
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
