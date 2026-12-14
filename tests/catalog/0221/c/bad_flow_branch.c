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

int branch_run(int background)
{
    thrd_t worker;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (thrd_create(&worker, work, NULL) == thrd_success) {
        if (background != 0) {
            (void)thrd_detach(worker);
        } else {
            (void)thrd_join(worker, NULL);
        }
    }
    mtx_destroy(&lock);
    return 0;
}
