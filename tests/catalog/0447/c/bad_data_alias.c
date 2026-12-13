#include <stdlib.h>

long alias_total(long *values, size_t count)
{
    long total = 0;
    long *view = values;
    free(values);
    for (size_t index = 0U; index < count; index++) {
        total += view[index];
    }
    return total;
}
