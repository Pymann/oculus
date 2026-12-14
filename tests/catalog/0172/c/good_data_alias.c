#include <stdlib.h>

int alias_sum(int count)
{
    int sum = 0;
    int *values = malloc((size_t)4 * sizeof *values);
    int *cursor;
    if (values == NULL) {
        return -1;
    }
    cursor = values;
    for (int index = 0; index < 4; index++) {
        cursor[index] = index * count;
        sum += cursor[index];
    }
    free(cursor);      /* the same block, released through the copy */
    return sum;
}
