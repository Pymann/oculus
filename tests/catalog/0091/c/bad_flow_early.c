#include <stdint.h>

uint32_t early_bit(unsigned position)
{
    if (position > 40U) {
        return 0U;
    }
    return (uint32_t)1U << position;
}
