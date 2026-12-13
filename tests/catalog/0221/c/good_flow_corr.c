#include <threads.h>

static mtx_t lock;
static int produced;

static int work(void *argument)
{
    (void)argument;
    (void)mtx_lock(&lock);
    produced++;
    (void)mtx_unlock(&lock);
    return 0;
}

int corr_run(void)
{
    thrd_t worker;
    int started;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    started = thrd_create(&worker, work, NULL) == thrd_success;
    if (started) {
        (void)thrd_join(worker, NULL);
    }
    mtx_destroy(&lock);
    return started ? 0 : -1;
}
