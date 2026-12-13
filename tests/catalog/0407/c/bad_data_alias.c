#include <threads.h>

static int alias_work(void *argument)
{
    return *(const int *)argument;
}

void alias_start(void)
{
    int value = 5;
    int *shared = &value;
    thrd_t worker;
    if (thrd_create(&worker, alias_work, shared) == thrd_success) {
        (void)thrd_detach(worker);
    }
}
