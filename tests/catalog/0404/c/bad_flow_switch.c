#include <threads.h>

enum switch_state { SWITCH_IDLE, SWITCH_BUSY, SWITCH_FAILED };

void switch_shutdown(mtx_t *lock, enum switch_state *state)
{
    (void)mtx_lock(lock);
    switch (*state) {
    case SWITCH_IDLE:
        (void)mtx_unlock(lock);
        break;
    case SWITCH_FAILED:
        *state = SWITCH_IDLE;   /* falls out with the lock held */
        break;
    default:
        (void)mtx_unlock(lock);
        return;
    }
    mtx_destroy(lock);
}
