#include <threads.h>

static int branch_work(void *argument)
{
    return *(const int *)argument;
}

int branch_start(int wait)
{
    int value = 5;
    thrd_t worker;
    if (thrd_create(&worker, branch_work, &value) != thrd_success) {
        return -1;
    }
    if (wait != 0) {
        (void)thrd_join(worker, NULL);
    }
    return 0;
}
