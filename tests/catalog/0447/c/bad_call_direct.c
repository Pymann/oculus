#include <stdlib.h>

int direct_resize(int *items, size_t count)
{
    int *bigger = realloc(items, count * sizeof *items);
    if (bigger != NULL) {
        return items[0];
    }
    return -1;
}
