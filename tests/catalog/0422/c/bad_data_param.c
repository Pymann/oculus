#include <stddef.h>

static int param_misses;

void param_store(int *out, int value)
{
    if (out == NULL) {
        param_misses++;
    }
    *out = value;
}
