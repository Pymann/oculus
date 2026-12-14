#define _POSIX_C_SOURCE 200809L
#include <netinet/in.h>
#include <stddef.h>

void loop_set_ports(struct sockaddr_in *addresses, const unsigned short *ports, size_t count)
{
    for (size_t index = 0; index < count; ++index) {
        addresses[index].sin_port = ports[index];
    }
}
