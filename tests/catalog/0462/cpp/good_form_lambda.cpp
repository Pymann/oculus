#include <arpa/inet.h>
#include <netinet/in.h>

void lambda_configure(sockaddr_in &address, unsigned short port)
{
    auto to_wire = [](unsigned short host) { return htons(host); };
    address.sin_family = AF_INET;
    address.sin_port = to_wire(port);
}
