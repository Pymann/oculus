#include <threads.h>

static cnd_t branch_changed;
static mtx_t branch_lock;
static int branch_ready;
static int branch_waiters;

void branch_wait(int count_waiter)
{
    (void)mtx_lock(&branch_lock);
    if (count_waiter) {
        branch_waiters++;
        while (branch_ready == 0) {
            (void)cnd_wait(&branch_changed, &branch_lock);
        }
        branch_waiters--;
    } else {
        while (branch_ready == 0) {
            (void)cnd_wait(&branch_changed, &branch_lock);
        }
    }
    (void)mtx_unlock(&branch_lock);
}
