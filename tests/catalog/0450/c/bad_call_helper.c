#include <stdlib.h>

static float *new_lane(void)
{
    return aligned_alloc(64U, 16U * sizeof(float));
}

float *helper_extend(size_t count)
{
    float *lane = new_lane();
    if (lane == NULL) {
        return NULL;
    }
    return realloc(lane, count * sizeof *lane);
}
