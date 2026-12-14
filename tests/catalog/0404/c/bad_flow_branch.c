#include <threads.h>

int branch_close(mtx_t *lock, const int *pending)
{
    (void)mtx_lock(lock);
    if (*pending != 0) {
        (void)mtx_unlock(lock);
        return -1;
    } else {
        /* nothing pending, but the unlock was forgotten here */
    }
    mtx_destroy(lock);
    return 0;
}
