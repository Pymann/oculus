#include <stdint.h>

void loop_ramp(uint8_t ramp[300])
{
    int32_t index;
    for (index = 0; index < 300; ++index) {
        ramp[index] = index;
    }
}
