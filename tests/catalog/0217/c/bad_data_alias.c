#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

int alias_run(void)
{
    thrd_t worker;
    thrd_t copy;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    copy = worker;
    (void)thrd_detach(copy);
    (void)thrd_join(worker, NULL);
    return 0;
}
