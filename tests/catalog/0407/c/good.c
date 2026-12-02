#include <threads.h>

static int work(void *argument)
{
    return *(const int *)argument;
}

void start(void)
{
    int value = 5;
    thrd_t worker;
    if (thrd_create(&worker, work, &value) == thrd_success) {
        (void)thrd_join(worker, NULL);
    }
}
