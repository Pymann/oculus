#include <stdlib.h>
#include <threads.h>

int ggoto_rebuild(size_t size)
{
    mtx_t guard;
    void *table;
    if (mtx_init(&guard, mtx_plain) != thrd_success) {
        return -1;
    }
    (void)mtx_lock(&guard);
    table = malloc(size);
    if (table == NULL) {
        goto unlock;
    }
    free(table);
unlock:
    (void)mtx_unlock(&guard);
    mtx_destroy(&guard);
    return 0;
}
