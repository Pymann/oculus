#include <stdint.h>

uint32_t loop_all_bits(void)
{
    uint32_t mask = 0U;
    unsigned index;
    for (index = 0U; index <= 32U; index++) {
        mask |= (uint32_t)1U << index;
    }
    return mask;
}
