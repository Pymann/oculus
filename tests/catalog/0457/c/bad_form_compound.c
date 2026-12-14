#define _XOPEN_SOURCE 700
#include <stdlib.h>

int compound_set_debug(void)
{
    return putenv((char[]){ "DEBUG=1" });
}
