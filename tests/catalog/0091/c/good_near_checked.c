#include <stdint.h>

uint32_t checked_bit(unsigned position)
{
    if (position >= 32U) {
        return 0U;
    }
    return (uint32_t)1U << position;
}
