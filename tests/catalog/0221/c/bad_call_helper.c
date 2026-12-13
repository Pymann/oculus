#include <threads.h>

static mtx_t lock;
static int produced;

static void record(void)
{
    (void)mtx_lock(&lock);
    produced++;
    (void)mtx_unlock(&lock);
}

static int work(void *argument)
{
    (void)argument;
    record();
    return 0;
}

int helper_run(void)
{
    thrd_t worker;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (thrd_create(&worker, work, NULL) == thrd_success) {
        mtx_destroy(&lock);
        (void)thrd_join(worker, NULL);
        return 0;
    }
    mtx_destroy(&lock);
    return -1;
}
