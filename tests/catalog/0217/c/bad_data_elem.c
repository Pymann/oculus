#include <threads.h>

#define WORKER_COUNT 4

static int work(void *argument) { (void)argument; return 0; }

int elem_run(void)
{
    thrd_t workers[WORKER_COUNT];
    int index;
    for (index = 0; index < WORKER_COUNT; ++index) {
        if (thrd_create(&workers[index], work, NULL) != thrd_success) {
            return -1;
        }
    }
    for (index = 0; index < WORKER_COUNT; ++index) {
        (void)thrd_join(workers[index], NULL);
    }
    for (index = 0; index < WORKER_COUNT; ++index) {
        (void)thrd_detach(workers[index]);
    }
    return 0;
}
