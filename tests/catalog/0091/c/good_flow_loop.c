#include <stdint.h>

uint32_t loop_low_bits(unsigned count)
{
    uint32_t mask = 0U;
    unsigned index;
    for (index = 0U; (index < count) && (index < 32U); index++) {
        mask |= (uint32_t)1U << index;
    }
    return mask;
}
