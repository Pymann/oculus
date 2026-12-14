#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

static int progress;

int corr_run(int background)
{
    thrd_t worker;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    if (background != 0) {
        (void)thrd_detach(worker);
    }
    progress++;
    if (background == 0) {
        (void)thrd_join(worker, NULL);
    }
    return 0;
}
