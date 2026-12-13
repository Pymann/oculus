#include <netinet/in.h>

void set_service_port(sockaddr_in &address, unsigned short port)
{
    address.sin_family = AF_INET;
    address.sin_port = port;
}
