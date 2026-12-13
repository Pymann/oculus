#include <stddef.h>

int early_value(int *slot)
{
    if (slot == NULL) {
        return 0;
    }
    return *slot;
}
