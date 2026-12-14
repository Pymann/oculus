#include <stddef.h>

static int *helper_find(int *items, int count, int key)
{
    int index;
    for (index = 0; index < count; ++index) {
        if (items[index] == key) {
            return &items[index];
        }
    }
    return NULL;
}

void helper_clear(int *items, int count, int key)
{
    int *found = helper_find(items, count, key);
    *found = 0;
}
