#include <errno.h>
#include <stdlib.h>

unsigned long parse(const char *text)
{
    errno = 0;
    return strtoul(text, NULL, 10);
}
