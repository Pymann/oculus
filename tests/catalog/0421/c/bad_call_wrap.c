#include <stdlib.h>

static long to_long(const char *text)
{
    return atol(text);
}

long wrap_timeout(const char *text)
{
    return to_long(text) * 1000L;
}
