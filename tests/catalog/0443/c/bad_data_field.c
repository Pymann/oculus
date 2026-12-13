#include <stdint.h>

struct field_packet {
    uint8_t ttl;
    uint8_t flags;
};

void field_init(struct field_packet *packet)
{
    int32_t hops = 300;
    packet->ttl = hops;
    packet->flags = 0U;
}
