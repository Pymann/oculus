#include <stdint.h>

static uint64_t masks(void)
{
    const uint32_t mask = UINT32_C(0xFF);
    const uint64_t wide = UINT64_C(0x123456789);
    return wide & mask;
}
