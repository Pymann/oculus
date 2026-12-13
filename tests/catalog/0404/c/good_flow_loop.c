#include <threads.h>

void gloop_drain(mtx_t *lock, int *queue, int count)
{
    int i;
    for (i = 0; i < count; i++) {
        (void)mtx_lock(lock);
        if (queue[i] < 0) {
            (void)mtx_unlock(lock);
            break;
        }
        queue[i] = 0;
        (void)mtx_unlock(lock);
    }
    mtx_destroy(lock);
}
