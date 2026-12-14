#include <errno.h>
#include <stdlib.h>
#include <string.h>

long branch_size(const char *text, int numeric, int *ok)
{
    long size;
    errno = 0;
    if (numeric != 0) {
        size = strtol(text, NULL, 10);
    } else {
        size = (long)strlen(text);
    }
    *ok = (errno == 0);
    return size;
}
