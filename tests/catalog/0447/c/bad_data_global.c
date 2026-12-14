#include <stdlib.h>

static int *global_table;

int global_shutdown(void)
{
    free(global_table);
    return global_table[0];
}
