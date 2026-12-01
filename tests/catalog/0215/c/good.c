#include <errno.h>
#include <stdlib.h>

int parse(const char *text, unsigned long *value)
{
    errno = 0;
    *value = strtoul(text, NULL, 10);
    return errno == 0;
}
