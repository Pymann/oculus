#include <stdlib.h>

int xfile_quiet(void)
{
    return getenv("QUIET") != NULL;
}
