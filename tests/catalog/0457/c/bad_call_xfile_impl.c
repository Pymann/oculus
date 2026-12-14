#define _XOPEN_SOURCE 700
#include <stdlib.h>

int xfile_env_put(char *entry)
{
    return putenv(entry);
}
