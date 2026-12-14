#include <threads.h>

#define WORKER_COUNT 4

static int work(void *argument) { (void)argument; return 0; }

int loop_run(void)
{
    thrd_t workers[WORKER_COUNT];
    int started = 0;
    int index;
    while (started < WORKER_COUNT) {
        if (thrd_create(&workers[started], work, NULL) != thrd_success) {
            break;
        }
        started++;
    }
    for (index = 0; index < started; ++index) {
        (void)thrd_join(workers[index], NULL);
    }
    return started;
}
