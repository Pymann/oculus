#include <threads.h>

int gbranch_close(mtx_t *lock, const int *pending)
{
    (void)mtx_lock(lock);
    if (*pending != 0) {
        (void)mtx_unlock(lock);
        return -1;
    } else {
        (void)mtx_unlock(lock);
    }
    mtx_destroy(lock);
    return 0;
}
