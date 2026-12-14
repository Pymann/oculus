#include <stdint.h>

uint32_t masked_rotate(uint32_t value, unsigned amount)
{
    const unsigned low = amount & 31U;
    const unsigned high = (32U - low) & 31U;
    return (value << low) | (value >> high);
}
