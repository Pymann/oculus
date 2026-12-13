#include <stdint.h>

int8_t switch_offset(int kind)
{
    int16_t offset = 0;
    switch (kind) {
    case 0:
        offset = 12;
        break;
    case 1:
        offset = 1000;
        break;
    default:
        break;
    }
    return (int8_t)offset;
}
