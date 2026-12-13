#include <threads.h>

static int loop_results[4];

static int loop_work(void *argument)
{
    int *slot = argument;
    *slot = 42;   /* every thread has its own element */
    return 0;
}

int loop_run(void)
{
    thrd_t threads[4];
    int index;
    int sum = 0;
    for (index = 0; index < 4; ++index) {
        (void)thrd_create(&threads[index], loop_work, &loop_results[index]);
    }
    for (index = 0; index < 4; ++index) {
        (void)thrd_join(threads[index], NULL);
        sum += loop_results[index];
    }
    return sum;
}
