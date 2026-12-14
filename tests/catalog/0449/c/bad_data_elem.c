#include <stdlib.h>

int *elem_series(int first)
{
    int *values = malloc(sizeof *values);
    if (values == NULL) {
        return NULL;
    }
    for (int index = 0; index < 8; index++) {
        values[index] = first + index;
    }
    return values;
}
