#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <sys/socket.h>
#include <unistd.h>

int write_announce(uint32_t node_id)
{
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        return -1;
    }
    uint32_t message = node_id;
    (void)write(sock, &message, sizeof message);
    return close(sock);
}
