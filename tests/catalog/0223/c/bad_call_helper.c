#include <threads.h>

static mtx_t helper_lock;
static int helper_jobs;

static void helper_leave(void)
{
    (void)mtx_unlock(&helper_lock);
}

int helper_run(int job)
{
    if (job < 0) {
        helper_leave();
        return -1;
    }
    (void)mtx_lock(&helper_lock);
    helper_jobs += job;
    helper_leave();
    return 0;
}
