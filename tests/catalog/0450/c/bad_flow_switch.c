#include <stdlib.h>

unsigned char *switch_buffer(int target, size_t size)
{
    unsigned char *buffer;
    switch (target) {
    case 1:
        buffer = aligned_alloc(4096U, 4096U);
        break;
    case 2:
        buffer = aligned_alloc(64U, 64U);
        break;
    default:
        buffer = malloc(64U);
        break;
    }
    if (buffer == NULL) {
        return NULL;
    }
    return realloc(buffer, size);
}
