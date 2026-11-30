#include <stdint.h>

void take(uint64_t value);

int32_t forms(uint8_t low, uint8_t high, int16_t delta, uint64_t *out)
{
    *out = low + high;
    take(low * 3U);
    return delta * delta;
}
