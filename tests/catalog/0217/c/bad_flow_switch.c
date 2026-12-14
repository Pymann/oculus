#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

enum run_mode { RUN_BACKGROUND, RUN_FOREGROUND };

int switch_run(enum run_mode mode)
{
    thrd_t worker;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    switch (mode) {
    case RUN_BACKGROUND:
        (void)thrd_detach(worker);
        /* break forgotten */
    case RUN_FOREGROUND:
        (void)thrd_join(worker, NULL);
        break;
    default:
        (void)thrd_join(worker, NULL);
        break;
    }
    return 0;
}
