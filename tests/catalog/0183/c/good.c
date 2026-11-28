#include <stdint.h>

static uint32_t ports(void)
{
    const uint16_t port = (uint16_t)8080U;
    const uint32_t wide = UINT32_C(8080);
    return wide + port;
}
