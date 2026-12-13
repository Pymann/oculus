#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

static int configure(int level) { return level < 0 ? -1 : 0; }

int goto_run(int level)
{
    thrd_t worker;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    if (configure(level) != 0) {
        (void)thrd_join(worker, NULL);
        goto fail;
    }
    (void)thrd_join(worker, NULL);
    return 0;
fail:
    (void)thrd_detach(worker);
    return -1;
}
