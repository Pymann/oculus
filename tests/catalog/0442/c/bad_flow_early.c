#include <stdlib.h>

void *early_table(size_t count, size_t size)
{
    if (count == 0U) {
        return NULL;
    }
    return malloc(count * size);
}
