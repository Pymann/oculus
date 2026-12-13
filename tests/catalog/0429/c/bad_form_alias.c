#include <stdarg.h>

typedef unsigned short port_number;

port_number alias_first_port(int count, ...)
{
    va_list args;
    va_start(args, count);
    port_number port = va_arg(args, port_number);
    va_end(args);
    return port;
}
