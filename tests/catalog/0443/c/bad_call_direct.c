#include <stdint.h>

static uint8_t direct_last;

static void direct_put(uint8_t byte)
{
    direct_last = byte;
}

void direct_send(void)
{
    int32_t marker = 512;
    direct_put(marker);
}
