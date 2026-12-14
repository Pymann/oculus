#define _POSIX_C_SOURCE 200809L
#include <netinet/in.h>

#define MACRO_DEFAULT_PORT 5000

void macro_default(struct sockaddr_in *address)
{
    address->sin_family = AF_INET;
    address->sin_port = MACRO_DEFAULT_PORT;
}
