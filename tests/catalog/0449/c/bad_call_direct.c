#include <stdlib.h>

struct direct_item {
    int key;
    int value;
    int flags;
};

struct direct_item *direct_shrink(struct direct_item *items)
{
    return realloc(items, sizeof items);
}
