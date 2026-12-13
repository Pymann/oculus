#define _POSIX_C_SOURCE 200809L
#include <netinet/in.h>

struct sockaddr_in global_server;

void global_configure(unsigned short port)
{
    global_server.sin_family = AF_INET;
    global_server.sin_port = port;
}
