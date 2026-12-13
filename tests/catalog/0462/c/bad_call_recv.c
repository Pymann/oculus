#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>

struct recv_header {
    uint32_t length;
    uint32_t sequence;
};

uint32_t recv_payload_length(int sock)
{
    struct recv_header header;
    if (recv(sock, &header, sizeof header, MSG_WAITALL) != (ssize_t)sizeof header) {
        return 0U;
    }
    return header.length;
}
