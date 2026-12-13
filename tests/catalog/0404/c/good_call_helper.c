#include <threads.h>

static void ghelper_release(mtx_t *lock)
{
    (void)mtx_unlock(lock);
}

void ghelper_finish(mtx_t *lock, int *count)
{
    (void)mtx_lock(lock);
    *count = 0;
    ghelper_release(lock);
    mtx_destroy(lock);
}
