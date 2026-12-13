#include <threads.h>

static int produced;

static int work(void *argument)
{
    mtx_t *lock = argument;
    (void)mtx_lock(lock);
    produced++;
    (void)mtx_unlock(lock);
    return 0;
}

int param_run(void)
{
    mtx_t lock;
    thrd_t worker;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (thrd_create(&worker, work, &lock) == thrd_success) {
        mtx_destroy(&lock);
        (void)thrd_join(worker, NULL);
        return 0;
    }
    mtx_destroy(&lock);
    return -1;
}
