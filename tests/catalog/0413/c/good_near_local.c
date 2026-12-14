#include <threads.h>

static _Thread_local int local_depth;

static int local_work(void *argument)
{
    (void)argument;
    local_depth++;
    return local_depth;
}

void local_run(void)
{
    thrd_t first;
    thrd_t second;
    (void)thrd_create(&first, local_work, NULL);
    (void)thrd_create(&second, local_work, NULL);
    local_depth = 5;
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
}
