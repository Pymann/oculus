#include <stdint.h>

uint32_t sum(uint16_t first, uint16_t second, uint32_t base)
{
    return base + ((uint32_t)first * second);
}
