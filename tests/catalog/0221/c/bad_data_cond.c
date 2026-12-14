#include <threads.h>

static mtx_t lock;
static cnd_t ready;
static int available;

static int consume(void *argument)
{
    (void)argument;
    (void)mtx_lock(&lock);
    while (available == 0) {
        (void)cnd_wait(&ready, &lock);
    }
    available--;
    (void)mtx_unlock(&lock);
    return 0;
}

int cond_run(void)
{
    thrd_t consumer;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (cnd_init(&ready) != thrd_success) {
        mtx_destroy(&lock);
        return -1;
    }
    if (thrd_create(&consumer, consume, NULL) == thrd_success) {
        (void)mtx_lock(&lock);
        available = 1;
        (void)cnd_signal(&ready);
        (void)mtx_unlock(&lock);
        cnd_destroy(&ready);
        (void)thrd_join(consumer, NULL);
    }
    mtx_destroy(&lock);
    return 0;
}
