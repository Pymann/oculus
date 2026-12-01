#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

void run(void)
{
    mtx_t lock;
    thrd_t worker;
    (void)mtx_init(&lock, mtx_plain);
    if (thrd_create(&worker, work, &lock) == thrd_success) {
        (void)thrd_join(worker, NULL);
    }
    mtx_destroy(&lock);
}
