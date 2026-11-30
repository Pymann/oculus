#include <stdint.h>

uint32_t product(uint16_t left, uint16_t right)
{
    uint16_t narrow = (uint16_t)(left * right);   /* same width: fine */
    return (uint32_t)left * (uint32_t)right + narrow;
}
