#include <errno.h>
#include <stdlib.h>

#define PARSE_HEX(text) strtoul((text), NULL, 16)

unsigned long macro_mask(const char *text)
{
    errno = 0;
    return PARSE_HEX(text);
}
