#include <threads.h>

static mtx_t same_lock;
static cnd_t same_work;
static int same_jobs;

int same_worker_fast(void)
{
    (void)mtx_lock(&same_lock);
    while (same_jobs == 0) {
        (void)cnd_wait(&same_work, &same_lock);
    }
    same_jobs--;
    (void)mtx_unlock(&same_lock);
    return 1;
}

int same_worker_slow(void)
{
    (void)mtx_lock(&same_lock);
    while (same_jobs == 0) {   /* the same predicate as same_worker_fast */
        (void)cnd_wait(&same_work, &same_lock);
    }
    same_jobs--;
    (void)mtx_unlock(&same_lock);
    return 2;
}

void same_submit(void)
{
    (void)mtx_lock(&same_lock);
    same_jobs++;
    (void)cnd_signal(&same_work);
    (void)mtx_unlock(&same_lock);
}
