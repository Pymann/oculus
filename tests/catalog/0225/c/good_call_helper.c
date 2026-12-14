#include <threads.h>

static cnd_t helper_changed;
static mtx_t helper_lock;
static int helper_state;

static void helper_wait_for(int wanted)
{
    (void)mtx_lock(&helper_lock);
    while (helper_state != wanted) {
        (void)cnd_wait(&helper_changed, &helper_lock);
    }
    (void)mtx_unlock(&helper_lock);
}

void helper_wait_cycle(void)
{
    helper_wait_for(1);
    helper_wait_for(2);
}
