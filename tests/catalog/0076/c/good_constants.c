#include <stdint.h>

int fits(uint8_t used, uint8_t extra, uint32_t limit)
{
    int small = (used + extra) < 300;          /* constant partner */
    uint32_t sum = limit + (uint32_t)used + extra;
    return small + (int)(sum > limit);
}
