#include <stdlib.h>

static char global_names[8][16];

void global_reset(void)
{
    free(global_names);
}
