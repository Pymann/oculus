#include <errno.h>
#include <stdlib.h>

int switch_parse(const char *text, int kind, double *out)
{
    errno = 0;
    switch (kind) {
    case 0:
        *out = strtod(text, NULL);
        break;
    case 1:
        *out = (double)strtoul(text, NULL, 16);
        break;
    default:
        *out = (double)atoi(text);
        break;
    }
    return (errno != 0) ? -1 : 0;
}
