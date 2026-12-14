#include <stdint.h>
#include <stdlib.h>

void *checked_blocks(size_t count)
{
    if (count > (SIZE_MAX / 64U)) {
        return NULL;
    }
    return malloc(count * 64U);
}
