#include <stdlib.h>

int alias_first_square(int base)
{
    int *values = malloc(4U * sizeof *values);
    int *cursor;
    if (values == NULL) {
        return -1;
    }
    cursor = values;
    for (int index = 0; index < 4; index++) {
        cursor[index] = (base + index) * (base + index);
    }
    return cursor[0];
}
