#include <stdint.h>

static const unsigned elem_shifts[4] = { 0U, 8U, 16U, 32U };

uint32_t elem_combine(const uint8_t bytes[4])
{
    uint32_t word = 0U;
    unsigned index;
    for (index = 0U; index < 4U; index++) {
        word |= (uint32_t)bytes[index] << elem_shifts[index];
    }
    return word;
}
