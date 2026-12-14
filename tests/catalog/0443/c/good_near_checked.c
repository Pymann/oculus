#include <stdint.h>

uint32_t checked_magnitude(int32_t value)
{
    if (value < 0) {
        return 0U;
    }
    return (uint32_t)value;
}
