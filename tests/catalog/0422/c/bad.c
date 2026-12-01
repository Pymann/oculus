#include <stdlib.h>

int *make(void)
{
    int *value = malloc(sizeof *value);
    *value = 0;
    return value;
}
