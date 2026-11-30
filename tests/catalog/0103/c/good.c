#include <stdbool.h>
#include <stddef.h>

static bool is_empty(int count)
{
    return count == 0;
}

int has_items(int count, const int *value)
{
    if (!is_empty(count) && (value != NULL)) {
        return 1;
    }
    return 0;
}
