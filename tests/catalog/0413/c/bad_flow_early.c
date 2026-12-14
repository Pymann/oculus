#include <threads.h>

static int early_state;

static int early_work(void *argument)
{
    (void)argument;
    early_state = 1;
    return 0;
}

int early_run(int abort_now)
{
    thrd_t worker;
    if (thrd_create(&worker, early_work, NULL) != thrd_success) {
        return -1;
    }
    if (abort_now) {
        early_state = -1;   /* worker may still run */
        return -1;
    }
    (void)thrd_join(worker, NULL);
    return early_state;
}
