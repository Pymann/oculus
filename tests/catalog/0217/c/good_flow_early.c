#include <threads.h>

static int work(void *argument) { (void)argument; return 0; }

int early_run(int background)
{
    thrd_t worker;
    int result = 0;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    if (background != 0) {
        (void)thrd_detach(worker);
        return 0;
    }
    (void)thrd_join(worker, &result);
    return result;
}
