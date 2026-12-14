#include <stdint.h>

int exact_overflow(uint8_t level)
{
    if (level > 255u) {
        return 1;
    }
    return 0;
}
