#include <stdatomic.h>
#include <threads.h>

static atomic_long atomic_done;

static int atomic_work(void *argument)
{
    (void)argument;
    atomic_fetch_add(&atomic_done, 1);
    return 0;
}

long atomic_run(void)
{
    thrd_t first;
    thrd_t second;
    (void)thrd_create(&first, atomic_work, NULL);
    (void)thrd_create(&second, atomic_work, NULL);
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
    return atomic_load(&atomic_done);
}
