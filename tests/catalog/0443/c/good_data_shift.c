#include <stdint.h>

void shift_split(uint32_t word, uint8_t bytes[4])
{
    bytes[0] = (uint8_t)(word >> 24);
    bytes[1] = (uint8_t)((word >> 16) & 0xFFU);
    bytes[2] = (uint8_t)((word >> 8) & 0xFFU);
    bytes[3] = (uint8_t)(word & 0xFFU);
}
