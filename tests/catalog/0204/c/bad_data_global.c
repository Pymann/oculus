#include <string.h>

static int global_limits[4];

void global_load(const int *source)
{
    (void)memcpy(global_limits, source, 8U * sizeof(int));
}
