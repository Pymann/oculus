#include <stdlib.h>

int elem_drop_tail(size_t count)
{
    int *items = malloc(count * sizeof *items + sizeof *items);
    if (items == NULL) {
        return -1;
    }
    items[0] = (int)count;
    free(&items[1]);
    return 0;
}
