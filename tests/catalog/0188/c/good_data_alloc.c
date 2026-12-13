#include <stdatomic.h>
#include <stdlib.h>

int alloc_ready(void)
{
    atomic_int *shared = malloc(sizeof *shared);
    int value;
    if (shared == NULL) {
        return -1;
    }
    atomic_init(shared, 5);
    value = atomic_load(shared);
    free(shared);
    return value;
}
