#include <threads.h>

static int early_work(void *argument)
{
    return *(const int *)argument;
}

int early_start(int limit)
{
    int value = limit;
    thrd_t worker;
    if (thrd_create(&worker, early_work, &value) != thrd_success) {
        return -1;
    }
    if (limit < 0) {
        return -2;
    }
    (void)thrd_join(worker, NULL);
    return 0;
}
