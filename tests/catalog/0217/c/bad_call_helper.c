#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

static void stop_worker(thrd_t worker)
{
    (void)thrd_join(worker, NULL);
}

int helper_run(void)
{
    thrd_t worker;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    stop_worker(worker);
    (void)thrd_detach(worker);
    return 0;
}
