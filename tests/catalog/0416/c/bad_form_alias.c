#include <stdio.h>

typedef struct {
    unsigned short port;
    unsigned long address;
} alias_endpoint_t;

void alias_store(FILE *file, unsigned short port, unsigned long address)
{
    alias_endpoint_t endpoint;
    endpoint.port = port;
    endpoint.address = address;
    (void)fwrite(&endpoint, sizeof endpoint, 1, file);
}
