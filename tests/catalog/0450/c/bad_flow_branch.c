#include <stdlib.h>

float *branch_resize(int vectorized, size_t count)
{
    float *data;
    if (vectorized) {
        data = aligned_alloc(64U, 256U);
    } else {
        data = malloc(256U);
    }
    if (data == NULL) {
        return NULL;
    }
    return realloc(data, count * sizeof *data);
}
