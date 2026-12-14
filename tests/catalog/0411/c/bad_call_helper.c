#include <threads.h>

static mtx_t helper_lock;
static cnd_t helper_done;
static int helper_finished[16];

static void helper_await(int job)
{
    while (helper_finished[job] == 0) {
        (void)cnd_wait(&helper_done, &helper_lock);
    }
}

void helper_join_job(int job)
{
    (void)mtx_lock(&helper_lock);
    helper_await(job);
    (void)mtx_unlock(&helper_lock);
}

void helper_finish_job(int job)
{
    (void)mtx_lock(&helper_lock);
    helper_finished[job] = 1;
    (void)cnd_signal(&helper_done);   /* may wake a waiter of another job */
    (void)mtx_unlock(&helper_lock);
}
