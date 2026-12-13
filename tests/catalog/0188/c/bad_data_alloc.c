#include <stdatomic.h>
#include <stdlib.h>

int alloc_read(void)
{
    atomic_int *shared = malloc(sizeof *shared);
    int value;
    if (shared == NULL) {
        return -1;
    }
    value = atomic_load(shared);
    free(shared);
    return value;
}
