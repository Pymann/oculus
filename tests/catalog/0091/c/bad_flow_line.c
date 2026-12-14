#include <stdint.h>

uint64_t line_high_mask(void)
{
    /* 1U is a 32-bit unsigned int: the 64-bit target does not help */
    uint64_t mask = 1U << 40U;
    return mask;
}
