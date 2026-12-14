#define _POSIX_C_SOURCE 200809L
#include <unistd.h>

struct direct_header {
    unsigned char kind;
    unsigned int length;
};

int direct_emit(int handle, unsigned int length)
{
    struct direct_header header;
    header.kind = 1;
    header.length = length;
    return write(handle, &header, sizeof header) == (ssize_t)sizeof header ? 0 : -1;
}
