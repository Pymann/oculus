#include <stddef.h>

static size_t header_size(int version)
{
    return (version >= 2) ? 32U : 0U;
}

int helper_header(int version)
{
    unsigned char header[header_size(version)];
    header[0] = (unsigned char)version;
    return header[0];
}
