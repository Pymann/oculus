#include <stdint.h>

void store(uint8_t small, int16_t number)
{
    uint32_t wide = small;
    int32_t bigger = number;
    uint8_t constant = 200;   /* fits */
    int8_t tiny = 5;          /* fits */
    (void)wide;
    (void)bigger;
    (void)constant;
    (void)tiny;
}
