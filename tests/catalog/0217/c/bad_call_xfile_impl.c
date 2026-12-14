#include <threads.h>

void xfile_finish(thrd_t worker)
{
    (void)thrd_join(worker, NULL);
}

void xfile_release(thrd_t worker)
{
    (void)thrd_join(worker, NULL);   /* xfile_start_detached detached it already */
}
