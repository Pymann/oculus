#include <stdlib.h>

static void drop(void)
{
    int *items = calloc(4U, sizeof *items);
    free(items);
    free(NULL);
}
