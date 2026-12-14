#include <stdio.h>

int mask_read_octet(FILE *stream)
{
    int octet = getc(stream) & 0xFF;
    if (octet == EOF) {
        return -1;
    }
    return octet;
}
