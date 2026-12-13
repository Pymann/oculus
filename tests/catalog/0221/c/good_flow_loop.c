#include <threads.h>

#define WORKER_COUNT 4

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

int loop_run(void)
{
    thrd_t workers[WORKER_COUNT];
    int started = 0;
    int index;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    while (started < WORKER_COUNT &&
           thrd_create(&workers[started], work, NULL) == thrd_success) {
        started++;
    }
    for (index = 0; index < started; ++index) {
        (void)thrd_join(workers[index], NULL);
    }
    mtx_destroy(&lock);
    return started;
}
