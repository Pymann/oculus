#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>

struct field_header {
    uint32_t length;
    uint16_t kind;
    uint16_t flags;
};

int field_send_header(int sock, uint32_t length, uint16_t kind)
{
    struct field_header header;
    header.length = length;
    header.kind = kind;
    header.flags = 0;
    return (int)send(sock, &header, sizeof header, 0);
}
