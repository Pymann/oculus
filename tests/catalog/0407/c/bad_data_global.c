#include <stddef.h>
#include <threads.h>

static const int *global_input;

static int global_work(void *argument)
{
    (void)argument;
    return *global_input;
}

void global_start(void)
{
    int value = 5;
    thrd_t worker;
    global_input = &value;
    if (thrd_create(&worker, global_work, NULL) == thrd_success) {
        (void)thrd_detach(worker);
    }
}
