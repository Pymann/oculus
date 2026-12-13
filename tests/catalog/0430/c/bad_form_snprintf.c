#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <sys/socket.h>
#include <sys/types.h>

int snprintf_reply(int peer, char *reply, size_t size)
{
    char request[128];
    const ssize_t got = recv(peer, request, sizeof request - 1U, 0);
    if (got <= 0) {
        return -1;
    }
    request[got] = '\0';
    return snprintf(reply, size, request);
}
