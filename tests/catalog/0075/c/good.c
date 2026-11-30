#include <stdint.h>

uint32_t product(uint16_t left, uint16_t right)
{
    uint32_t result = (uint32_t)left * right;
    uint16_t same = (uint16_t)(left + right);
    (void)same;
    return result;
}
