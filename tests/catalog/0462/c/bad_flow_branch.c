#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <netinet/in.h>

void branch_set_port(struct sockaddr_in *address, unsigned short port, int use_default)
{
    if (use_default) {
        address->sin_port = htons(8080);
    } else {
        address->sin_port = port;
    }
}
