#include <threads.h>

void gcorr_reset(mtx_t *lock, int shared, int *value)
{
    if (shared != 0) {
        (void)mtx_lock(lock);
    }
    *value = 0;
    if (shared != 0) {
        (void)mtx_unlock(lock);
    }
    mtx_destroy(lock);
}
