#include <stdlib.h>
#include <threads.h>

int goto_rebuild(size_t size)
{
    mtx_t guard;
    void *table;
    if (mtx_init(&guard, mtx_plain) != thrd_success) {
        return -1;
    }
    (void)mtx_lock(&guard);
    table = malloc(size);
    if (table == NULL) {
        goto out;   /* jumps over the unlock */
    }
    free(table);
    (void)mtx_unlock(&guard);
out:
    mtx_destroy(&guard);
    return 0;
}
