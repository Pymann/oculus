#include <threads.h>

static mtx_t lock;

static int work(void *argument)
{
    (void)argument;
    (void)mtx_lock(&lock);
    (void)mtx_unlock(&lock);
    return 0;
}

void run(void)
{
    thrd_t worker;
    (void)mtx_init(&lock, mtx_plain);
    if (thrd_create(&worker, work, NULL) == thrd_success) {
        mtx_destroy(&lock);
        (void)thrd_join(worker, NULL);
    }
}
