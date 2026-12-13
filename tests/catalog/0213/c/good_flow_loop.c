#include <stdio.h>

static long count_bytes(FILE *stream)
{
    long total = 0;
    int byte;
    while ((byte = fgetc(stream)) != EOF) {
        total += byte;
    }
    return total;
}
