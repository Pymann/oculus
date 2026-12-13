#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

static int ntohs_status(int sock)
{
    unsigned char packet[64];
    uint16_t status;
    if (recv(sock, packet, sizeof packet, 0) < 2) {
        return -1;
    }
    (void)memcpy(&status, packet, sizeof status);
    return ntohs(status);
}
