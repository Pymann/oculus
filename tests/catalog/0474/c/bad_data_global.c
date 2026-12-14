#include <stdlib.h>

static const char global_port[4] = "8080";

int global_port_number(void)
{
    return atoi(global_port);
}
