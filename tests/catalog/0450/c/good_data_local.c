#include <stddef.h>
#include <stdlib.h>

int *local_fundamental(size_t count)
{
    const size_t align = _Alignof(max_align_t);
    int *items = aligned_alloc(align, align * 4U);
    if (items == NULL) {
        return NULL;
    }
    return realloc(items, count * sizeof *items);
}
