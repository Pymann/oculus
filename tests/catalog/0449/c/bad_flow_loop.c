#include <stdlib.h>

int *loop_collect(const int *input, size_t length)
{
    int *items = NULL;
    for (size_t count = 1U; count <= length; count++) {
        int *bigger = realloc(items, count);
        if (bigger == NULL) {
            free(items);
            return NULL;
        }
        items = bigger;
        items[count - 1U] = input[count - 1U];
    }
    return items;
}
