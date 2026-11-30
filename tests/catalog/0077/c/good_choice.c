#include <stdint.h>

int store(unsigned char *out, uint32_t value);

uint8_t put(unsigned char *out, uint32_t value)
{
    return (uint8_t)((value < 0x80U) ? 1 : store(out, value));  /* no composite operand */
}
