#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>

static int serial_send_length(int sock, uint32_t length)
{
    unsigned char bytes[4];
    bytes[0] = (unsigned char)(length >> 24);
    bytes[1] = (unsigned char)(length >> 16);
    bytes[2] = (unsigned char)(length >> 8);
    bytes[3] = (unsigned char)length;
    return (int)send(sock, bytes, sizeof bytes, 0);
}
