#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

static int byte_send_hello(int sock, uint8_t version)
{
    char message[16];
    message[0] = (char)version;
    (void)memcpy(&message[1], "HELLO\n", 6U);
    return (int)send(sock, message, 7U, 0);
}
