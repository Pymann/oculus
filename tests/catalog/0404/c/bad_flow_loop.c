#include <threads.h>

void loop_drain(mtx_t *lock, int *queue, int count)
{
    int i;
    for (i = 0; i < count; i++) {
        (void)mtx_lock(lock);
        if (queue[i] < 0) {
            break;   /* leaves the loop with the lock held */
        }
        queue[i] = 0;
        (void)mtx_unlock(lock);
    }
    mtx_destroy(lock);
}
