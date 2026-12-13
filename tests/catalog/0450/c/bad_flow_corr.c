#include <stdlib.h>

int *corr_grow(int use_simd, size_t count)
{
    int *items;
    if (use_simd) {
        items = aligned_alloc(32U, 128U);
    } else {
        items = calloc(32U, sizeof *items);
    }
    if (items == NULL) {
        return NULL;
    }
    if (use_simd) {
        return realloc(items, count * sizeof *items);
    }
    return items;
}
