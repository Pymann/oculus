#include <stdint.h>

static uint16_t helper_port(int32_t port)
{
    return (uint16_t)port;
}

uint16_t helper_default_port(void)
{
    return helper_port(70000);
}
