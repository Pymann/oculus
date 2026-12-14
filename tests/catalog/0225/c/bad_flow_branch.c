#include <threads.h>

static cnd_t branch_changed;
static mtx_t branch_fast;
static mtx_t branch_slow;
static int branch_ready;

void branch_wait(int fast)
{
    if (fast) {
        (void)mtx_lock(&branch_fast);
        while (branch_ready == 0) {
            (void)cnd_wait(&branch_changed, &branch_fast);
        }
        (void)mtx_unlock(&branch_fast);
    } else {
        (void)mtx_lock(&branch_slow);
        while (branch_ready == 0) {
            (void)cnd_wait(&branch_changed, &branch_slow);
        }
        (void)mtx_unlock(&branch_slow);
    }
}
