#include <string.h>

static void copy_bytes(void *target, const void *source, size_t size)
{
    (void)memcpy(target, source, size);
}

void helper_split(unsigned char packet[32])
{
    unsigned char header[4];
    copy_bytes(header, packet, sizeof header);
    copy_bytes(packet + 16, packet, 16U);
}
