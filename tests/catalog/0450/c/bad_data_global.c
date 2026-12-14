#include <stdlib.h>

static float *global_weights;

int global_setup(void)
{
    global_weights = aligned_alloc(64U, 64U * sizeof(float));
    return (global_weights == NULL) ? -1 : 0;
}

int global_extend(size_t count)
{
    float *weights;
    if (global_setup() != 0) {
        return -1;
    }
    weights = realloc(global_weights, count * sizeof *weights);
    if (weights == NULL) {
        return -1;
    }
    global_weights = weights;
    return 0;
}
