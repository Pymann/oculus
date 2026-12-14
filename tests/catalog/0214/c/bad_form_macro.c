#include <errno.h>
#include <stdlib.h>

#define TO_SIZE(text) strtoul((text), NULL, 10)

unsigned long macro_size(const char *text)
{
    unsigned long size = TO_SIZE(text);
    return (errno == ERANGE) ? 0UL : size;
}
