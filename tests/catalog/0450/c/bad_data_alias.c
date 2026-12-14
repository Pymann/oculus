#include <stdlib.h>

void *alias_reshape(size_t size)
{
    long *table = aligned_alloc(64U, 256U);
    void *raw = table;
    if (raw == NULL) {
        return NULL;
    }
    return realloc(raw, size);
}
