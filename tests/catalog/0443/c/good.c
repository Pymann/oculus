#include <stdint.h>

uint8_t low_byte(int32_t value)
{
    if ((value >= 0) && (value <= 255)) {
        return (uint8_t)value;
    }
    return 0U;
}

uint8_t masked(uint32_t value)
{
    return (uint8_t)(value & 0xFFU);   /* range known to fit */
}
