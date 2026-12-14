#include <stdlib.h>

int corr_keep(int *values, int done)
{
    int first = -1;
    if (done) {
        free(values);
    }
    if (!done) {
        first = values[0];
    }
    return first;
}
