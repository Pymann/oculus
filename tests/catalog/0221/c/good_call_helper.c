#include <threads.h>

#define WORKER_COUNT 2

static cnd_t ready;
static mtx_t lock;
static int go;

static int work(void *argument)
{
    (void)argument;
    (void)mtx_lock(&lock);
    while (go == 0) {
        (void)cnd_wait(&ready, &lock);
    }
    (void)mtx_unlock(&lock);
    return 0;
}

static void join_all(thrd_t *workers, int count)
{
    int index;
    for (index = 0; index < count; ++index) {
        (void)thrd_join(workers[index], NULL);
    }
}

int helper_run(void)
{
    thrd_t workers[WORKER_COUNT];
    int started = 0;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (cnd_init(&ready) != thrd_success) {
        mtx_destroy(&lock);
        return -1;
    }
    while (started < WORKER_COUNT &&
           thrd_create(&workers[started], work, NULL) == thrd_success) {
        started++;
    }
    (void)mtx_lock(&lock);
    go = 1;
    (void)cnd_broadcast(&ready);
    (void)mtx_unlock(&lock);
    join_all(workers, started);
    cnd_destroy(&ready);
    mtx_destroy(&lock);
    return 0;
}
