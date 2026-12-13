#include <stdint.h>

uint8_t branch_small_level(int boost)
{
    int32_t level = 10;
    if (boost != 0) {
        level = 200;
    }
    return (uint8_t)level;
}
