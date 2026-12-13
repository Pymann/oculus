#include <threads.h>

static int helper_work(void *argument)
{
    return *(const int *)argument;
}

static int spawn_detached(void *argument)
{
    thrd_t worker;
    int result = thrd_create(&worker, helper_work, argument);
    if (result == thrd_success) {
        result = thrd_detach(worker);
    }
    return result;
}

int helper_start(void)
{
    int value = 5;
    return spawn_detached(&value);
}
