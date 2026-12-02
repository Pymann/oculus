#include <threads.h>

static int shared_value = 5;

static int work(void *argument)
{
    return *(const int *)argument;
}

void start(void)
{
    thrd_t worker;
    if (thrd_create(&worker, work, &shared_value) == thrd_success) {
        (void)thrd_detach(worker);
    }
}
