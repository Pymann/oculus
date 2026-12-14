#define _POSIX_C_SOURCE 200809L
#include <netinet/in.h>
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>

struct sendto_ping {
    uint8_t type;
    uint8_t code;
    uint16_t sequence;
};

int sendto_send_ping(int sock, const struct sockaddr_in *peer, uint16_t sequence)
{
    struct sendto_ping ping;
    ping.type = 8U;
    ping.code = 0U;
    ping.sequence = sequence;
    return (int)sendto(sock, &ping, sizeof ping, 0,
                       (const struct sockaddr *)peer, sizeof *peer);
}
