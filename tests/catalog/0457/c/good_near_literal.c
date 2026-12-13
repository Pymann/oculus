#define _XOPEN_SOURCE 700
#include <stdlib.h>

int literal_set_quiet(void)
{
    return putenv((char *)"QUIET=1");
}
