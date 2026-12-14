#include <stdlib.h>

void alias_countdown(size_t count)
{
    int *values = malloc(count * sizeof *values);
    int *cursor = values;
    for (size_t index = 0; index < count; ++index) {
        *cursor = (int)(count - index);
        ++cursor;
    }
    free(values);
}
