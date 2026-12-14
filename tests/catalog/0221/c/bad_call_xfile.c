#include <threads.h>

mtx_t xfile_lock;

int xfile_work(void *argument);
void xfile_cleanup(void);

int xfile_run(void)
{
    thrd_t worker;
    if (mtx_init(&xfile_lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (thrd_create(&worker, xfile_work, NULL) == thrd_success) {
        mtx_destroy(&xfile_lock);
        (void)thrd_join(worker, NULL);
        return 0;
    }
    mtx_destroy(&xfile_lock);
    return -1;
}

int xfile_run_cleanup_first(void)
{
    thrd_t worker;
    if (mtx_init(&xfile_lock, mtx_plain) != thrd_success) {
        return -1;
    }
    if (thrd_create(&worker, xfile_work, NULL) == thrd_success) {
        xfile_cleanup();
        (void)thrd_join(worker, NULL);
        return 0;
    }
    xfile_cleanup();
    return -1;
}
