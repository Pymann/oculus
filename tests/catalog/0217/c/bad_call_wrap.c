#include <threads.h>

static int work(void *argument) { (void)argument; return 3; }

static int wait_for(thrd_t worker)
{
    int result = 0;
    (void)thrd_join(worker, &result);
    return result;
}

int wrap_run(void)
{
    thrd_t worker;
    int first;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    first = wait_for(worker);
    return first + wait_for(worker);
}
