#include <stdint.h>

double ratio(int32_t part, int32_t whole, uint8_t step)
{
    uint32_t sum = (uint32_t)(part + whole);
    uint64_t wide = (uint64_t)(step + 1U);
    return (double)(part / whole) + (double)sum + (double)wide;
}
