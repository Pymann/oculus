#include <string.h>

static void copy_bytes(void *target, const void *source, size_t size)
{
    (void)memcpy(target, source, size);
}

void helper_drop_header(unsigned char *packet)
{
    copy_bytes(packet, packet + 4, 16U);
}
