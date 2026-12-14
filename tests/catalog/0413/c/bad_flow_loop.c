#include <threads.h>

static long loop_done;

static int loop_work(void *argument)
{
    (void)argument;
    loop_done++;
    return 0;
}

void loop_run(void)
{
    thrd_t threads[4];
    int index;
    for (index = 0; index < 4; ++index) {
        (void)thrd_create(&threads[index], loop_work, NULL);
    }
    for (index = 0; index < 4; ++index) {
        (void)thrd_join(threads[index], NULL);
    }
}
