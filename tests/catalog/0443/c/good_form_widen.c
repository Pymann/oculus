#include <stdint.h>

int64_t widen_sum(int16_t small, uint8_t byte, int32_t middle)
{
    int32_t wider = small;
    int64_t widest = middle;
    return widest + wider + byte;
}
