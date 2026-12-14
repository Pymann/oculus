#include <threads.h>

void xfile_acquire(mtx_t *lock);
void xfile_discard(mtx_t *lock);

void xfile_close(mtx_t *lock)
{
    xfile_acquire(lock);
    mtx_destroy(lock);
}

void xfile_abandon(mtx_t *lock)
{
    (void)mtx_lock(lock);
    xfile_discard(lock);
}
