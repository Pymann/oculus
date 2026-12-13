#include <threads.h>

static int branch_good_work(void *argument)
{
    return *(const int *)argument;
}

int branch_good_start(int verbose)
{
    int value = 5;
    int code = 0;
    thrd_t worker;
    if (thrd_create(&worker, branch_good_work, &value) != thrd_success) {
        return -1;
    }
    if (verbose != 0) {
        (void)thrd_join(worker, &code);
    } else {
        (void)thrd_join(worker, NULL);
    }
    return code;
}
