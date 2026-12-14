#include <threads.h>

static mtx_t lock;
static int produced;

static void lock_free(mtx_t *target)
{
    mtx_destroy(target);
}

static int work(void *argument)
{
    (void)argument;
    (void)mtx_lock(&lock);
    produced++;
    (void)mtx_unlock(&lock);
    return 0;
}

int wrap_run(void)
{
    thrd_t worker;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (thrd_create(&worker, work, NULL) == thrd_success) {
        lock_free(&lock);
        (void)thrd_join(worker, NULL);
        return 0;
    }
    lock_free(&lock);
    return -1;
}
