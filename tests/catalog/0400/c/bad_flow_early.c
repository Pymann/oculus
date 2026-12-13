#include <stddef.h>

int early_sum(size_t count)
{
    if (count == 0U) {
        return 0;
    }
    int values[count];
    values[0] = 1;
    return values[0];
}
