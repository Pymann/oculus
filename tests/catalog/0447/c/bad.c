#include <stdlib.h>

int last_value(int *items)
{
    free(items);
    return items[0];
}
