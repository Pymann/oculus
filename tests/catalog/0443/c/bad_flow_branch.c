#include <stdint.h>

uint8_t branch_level(int boost)
{
    int32_t level = 10;
    if (boost != 0) {
        level = 1000;
    }
    return (uint8_t)level;
}
