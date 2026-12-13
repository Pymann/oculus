#include <stdlib.h>

int *loop_zeroed(size_t count)
{
    int *items = malloc(count * sizeof *items);
    size_t index;
    for (index = 0U; index < count; ++index) {
        items[index] = 0;
    }
    return items;
}
