#include <stdint.h>

void store(uint32_t wide, int32_t number, float real)
{
    uint8_t small = wide;
    uint32_t changed = number;
    int32_t whole = real;
    (void)small;
    (void)changed;
    (void)whole;
}
