#include <threads.h>

extern mtx_t xfile_lock;
static int produced;

int xfile_work(void *argument)
{
    (void)argument;
    (void)mtx_lock(&xfile_lock);
    produced++;
    (void)mtx_unlock(&xfile_lock);
    return 0;
}

void xfile_cleanup(void)
{
    mtx_destroy(&xfile_lock);   /* xfile_run_cleanup_first calls it before the join */
}
