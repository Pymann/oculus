#include <stdint.h>

int fits(uint8_t used, uint8_t extra, uint32_t limit, uint32_t *total)
{
    *total += (used + extra);
    return (used + extra) <= limit;
}
