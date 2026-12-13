#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <sys/socket.h>
#include <sys/types.h>

int elem_send_counts(int sock, uint32_t received, uint32_t dropped)
{
    uint32_t words[2];
    words[0] = received;
    words[1] = dropped;
    return (int)send(sock, words, sizeof words, 0);
}
