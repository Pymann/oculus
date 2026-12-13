#include <stdlib.h>

#define CACHE_LINE 64U
#define CACHE_ALLOC(size) aligned_alloc(CACHE_LINE, (size))

int *macro_grow(size_t count)
{
    int *counters = CACHE_ALLOC(CACHE_LINE);
    if (counters == NULL) {
        return NULL;
    }
    return realloc(counters, count * sizeof *counters);
}
