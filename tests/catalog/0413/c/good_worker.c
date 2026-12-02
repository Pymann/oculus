#include <threads.h>

int total;
mtx_t lock;

static void add(int amount)
{
    total += amount;   /* every caller holds lock */
}

static int work(void *argument)
{
    (void)argument;
    (void)mtx_lock(&lock);
    add(1);
    (void)mtx_unlock(&lock);
    return 0;
}

void run_workers(void)
{
    thrd_t first;
    thrd_t second;
    (void)thrd_create(&first, work, NULL);
    (void)thrd_create(&second, work, NULL);
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
}
