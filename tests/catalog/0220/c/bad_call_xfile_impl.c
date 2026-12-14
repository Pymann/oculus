#include <threads.h>

int xfile_lock_create(mtx_t *lock, int threaded)
{
    if (threaded == 0) {
        return thrd_success;   /* single threaded: no lock needed */
    }
    return mtx_init(lock, mtx_plain);
}

void xfile_locked_add(mtx_t *lock, int *target, int amount)
{
    (void)mtx_lock(lock);   /* xfile_sum passes a lock it never created */
    *target += amount;
    (void)mtx_unlock(lock);
}
