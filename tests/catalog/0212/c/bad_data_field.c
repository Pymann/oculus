#include <threads.h>
#include <time.h>

struct job_queue {
    mtx_t lock;
    int pending;
};

static struct job_queue jobs;

int field_setup(void)
{
    jobs.pending = 0;
    return mtx_init(&jobs.lock, mtx_plain);
}

int field_take(const struct timespec *until)
{
    int taken = 0;
    if (mtx_timedlock(&jobs.lock, until) == thrd_success) {
        if (jobs.pending > 0) {
            jobs.pending--;
            taken = 1;
        }
        (void)mtx_unlock(&jobs.lock);
    }
    return taken;
}
