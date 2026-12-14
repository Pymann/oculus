#include <stdlib.h>

void param_release(char *buffer)
{
    free(buffer);
    buffer = NULL;
}
