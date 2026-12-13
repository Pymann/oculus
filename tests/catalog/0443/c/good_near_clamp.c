#include <stdint.h>

uint8_t clamp_channel(int32_t value)
{
    if (value > 255) {
        value = 255;
    }
    if (value < 0) {
        value = 0;
    }
    return (uint8_t)value;
}
