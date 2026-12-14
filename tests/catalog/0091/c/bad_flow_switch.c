#include <stdint.h>

uint32_t switch_unit(int kind, uint32_t count)
{
    unsigned shift = 0U;
    switch (kind) {
    case 1:
        shift = 10U;
        break;
    case 2:
        shift = 20U;
        break;
    case 3:
        shift = 32U;
        break;
    default:
        break;
    }
    return count << shift;
}
