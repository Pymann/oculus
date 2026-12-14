#include <stdlib.h>

struct endpoint {
    const char *host;
    int port;
};

void field_set_port(struct endpoint *target, const char *text)
{
    target->port = atoi(text);
}
