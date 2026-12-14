#include <stdint.h>

uint32_t branch_scale(uint32_t value, int wide)
{
    unsigned amount;
    if (wide != 0) {
        amount = 32U;
    } else {
        amount = 4U;
    }
    return value << amount;
}
