#include <threads.h>

static int escape_work(void *argument)
{
    return *(const int *)argument;
}

int escape_start(thrd_t *handle)
{
    int value = 5;
    thrd_t worker;
    if (thrd_create(&worker, escape_work, &value) != thrd_success) {
        return -1;
    }
    *handle = worker;   /* joined by the caller, after value is gone */
    return 0;
}
