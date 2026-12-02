#include <stdint.h>
#include <stdlib.h>

void *table(size_t count, size_t size)
{
    if ((size != 0U) && (count > SIZE_MAX / size)) {
        return NULL;
    }
    return malloc(count * size);
}

uint32_t hash_step(uint32_t hash, uint8_t byte)
{
    return (hash * 31U) + byte;   /* wrapping is intended in a hash */
}
