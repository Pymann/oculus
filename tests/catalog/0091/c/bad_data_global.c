#include <stdint.h>

static const unsigned global_shift = 33U;

uint32_t global_pack(uint32_t value)
{
    return value >> global_shift;
}
