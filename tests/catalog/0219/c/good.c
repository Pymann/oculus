#include <threads.h>

static mtx_t lock;

static int work(void *argument) { (void)argument; return 0; }

void run(void)
{
    thrd_t worker;
    (void)mtx_init(&lock, mtx_plain);
    if (thrd_create(&worker, work, NULL) == thrd_success) {
        (void)thrd_join(worker, NULL);
    }
    mtx_destroy(&lock);
}
