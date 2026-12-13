#include <errno.h>
#include <stdlib.h>

int strtod_scale(const char *text, double *scale)
{
    char *end = NULL;
    errno = 0;
    const double value = strtod(text, &end);
    if ((end == text) || (*end != '\0') || (errno == ERANGE)) {
        return -1;
    }
    *scale = value;
    return 0;
}
