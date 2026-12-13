#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

int fptr_run(void)
{
    int (*release)(thrd_t) = thrd_detach;
    thrd_t worker;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    (void)release(worker);
    (void)thrd_join(worker, NULL);
    return 0;
}
