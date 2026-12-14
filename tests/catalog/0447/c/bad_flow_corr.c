#include <stdlib.h>

int corr_take(int *values, int owned)
{
    int first = 0;
    if (owned) {
        free(values);
    }
    if (owned) {
        first = values[0];
    }
    return first;
}
