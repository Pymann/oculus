#include <stdint.h>
#include <threads.h>

static int value_work(void *argument)
{
    return (int)(intptr_t)argument;
}

void value_start(void)
{
    int value = 5;
    thrd_t worker;
    if (thrd_create(&worker, value_work, (void *)(intptr_t)value) == thrd_success) {
        (void)thrd_detach(worker);
    }
}
