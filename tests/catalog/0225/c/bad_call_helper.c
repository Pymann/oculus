#include <threads.h>

static cnd_t helper_changed;
static mtx_t helper_first;
static mtx_t helper_second;
static int helper_ready;

static void helper_wait(cnd_t *condition, mtx_t *guard)
{
    (void)mtx_lock(guard);
    while (helper_ready == 0) {
        (void)cnd_wait(condition, guard);
    }
    (void)mtx_unlock(guard);
}

void helper_wait_both(void)
{
    helper_wait(&helper_changed, &helper_first);
    helper_wait(&helper_changed, &helper_second);
}
