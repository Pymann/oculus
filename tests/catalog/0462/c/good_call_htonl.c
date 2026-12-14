#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>

struct htonl_header {
    uint32_t length;
    uint16_t kind;
    uint16_t flags;
};

static int htonl_send_header(int sock, uint32_t length, uint16_t kind)
{
    struct htonl_header header;
    header.length = htonl(length);
    header.kind = htons(kind);
    header.flags = 0;
    return (int)send(sock, &header, sizeof header, 0);
}
