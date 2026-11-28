#include <stdint.h>

static uint32_t bit(uint32_t position)
{
    uint32_t result = 0U;
    if (position < 32U) {
        result = (uint32_t)1U << position;
    }
    return result;
}
