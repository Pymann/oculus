#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

int elem_run(void)
{
    thrd_t workers[2];
    if (thrd_create(&workers[0], work, NULL) != thrd_success) {
        return -1;
    }
    if (thrd_create(&workers[1], work, NULL) != thrd_success) {
        (void)thrd_join(workers[0], NULL);
        return -1;
    }
    (void)thrd_detach(workers[0]);
    (void)thrd_join(workers[1], NULL);
    return 0;
}
