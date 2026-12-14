#include <stdio.h>

long loop_count_bytes(FILE *stream)
{
    long total = 0;
    unsigned char byte;
    while ((byte = (unsigned char)fgetc(stream)) != EOF) {
        total += byte;
    }
    return total;
}
