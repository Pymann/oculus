#include <threads.h>

void xfile_acquire(mtx_t *lock)
{
    (void)mtx_lock(lock);
}

void xfile_discard(mtx_t *lock)
{
    mtx_destroy(lock);   /* xfile_abandon calls it with the lock held */
}
