#include <stdlib.h>

int last_value(int *items)
{
    int value = items[0];
    free(items);
    items = NULL;
    return value;
}

int *grow(int *items, size_t count)
{
    int *bigger = realloc(items, count * sizeof *items);
    if (bigger == NULL) {
        return items;   /* realloc failed: items still valid */
    }
    return bigger;
}
