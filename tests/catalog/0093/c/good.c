#include <stdint.h>

static uint32_t masks(void)
{
    const uint32_t all_bits = ~0U;
    const uint32_t limit = 0xFFFFFFF0U + 0x0FU;
    return all_bits & limit;
}
