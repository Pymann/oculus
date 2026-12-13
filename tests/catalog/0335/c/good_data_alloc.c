#include <stdlib.h>

int alloc_read_later(int seed)
{
    int *pointer;
    int result;
    {
        int *cell = malloc(sizeof *cell);
        if (cell == NULL) {
            return -1;
        }
        *cell = seed;
        pointer = cell;
    }
    result = *pointer;
    free(pointer);
    return result;
}
