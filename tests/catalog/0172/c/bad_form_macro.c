#include <stdlib.h>

#define NEW_ARRAY(type, count) ((type *)calloc((count), sizeof(type)))

long macro_total(const long *input, size_t count)
{
    long total = 0;
    long *work = NEW_ARRAY(long, count);
    if (work == NULL) {
        return -1;
    }
    for (size_t index = 0U; index < count; index++) {
        work[index] = input[index] * 2;
        total += work[index];
    }
    return total;
}
