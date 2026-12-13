#include <threads.h>

void xfile_finish(thrd_t worker);
void xfile_release(thrd_t worker);

static int work(void *argument) { (void)argument; return 0; }

int xfile_run(void)
{
    thrd_t worker;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    xfile_finish(worker);
    (void)thrd_detach(worker);
    return 0;
}

int xfile_start_detached(void)
{
    thrd_t worker;
    if (thrd_create(&worker, work, NULL) != thrd_success) {
        return -1;
    }
    (void)thrd_detach(worker);
    xfile_release(worker);
    return 0;
}
