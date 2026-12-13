#include <stdlib.h>

static short *new_plain_lane(void)
{
    return calloc(16U, sizeof(short));
}

short *helper_widen(size_t count)
{
    short *lane = new_plain_lane();
    if (lane == NULL) {
        return NULL;
    }
    return realloc(lane, count * sizeof *lane);
}
