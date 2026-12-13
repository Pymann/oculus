#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

int recvfrom_status(int sock)
{
    unsigned char packet[64];
    uint16_t status;
    if (recvfrom(sock, packet, sizeof packet, 0, NULL, NULL) < 2) {
        return -1;
    }
    (void)memcpy(&status, packet, sizeof status);
    return status;
}
