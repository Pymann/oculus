#include <stdint.h>

/* an 8-bit operand is promoted to int first: a shift by 8 is in range */
unsigned promoted_word(uint8_t high, uint8_t low)
{
    return (unsigned)((high << 8) | low);
}
