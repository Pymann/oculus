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

static int prepare(int size) { return size > 0 ? 0 : -1; }

int goto_run(int size)
{
    thrd_t worker;
    int result = -1;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        goto cleanup;
    }
    if (prepare(size) != 0) {
        goto cleanup;
    }
    (void)thrd_join(worker, NULL);
    result = 0;
cleanup:
    mtx_destroy(&lock);
    return result;
}
