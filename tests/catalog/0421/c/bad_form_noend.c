#include <errno.h>
#include <stdlib.h>

int noend_ratio(const char *text, double *ratio)
{
    errno = 0;
    *ratio = strtod(text, NULL);
    return (errno == ERANGE) ? -1 : 0;
}
