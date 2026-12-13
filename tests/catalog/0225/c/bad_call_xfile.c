#include <threads.h>

extern cnd_t xfile_changed;
extern int xfile_ready;
static mtx_t xfile_local_lock;

void xfile_wait_here(void)
{
    (void)mtx_lock(&xfile_local_lock);
    while (xfile_ready == 0) {
        (void)cnd_wait(&xfile_changed, &xfile_local_lock);
    }
    (void)mtx_unlock(&xfile_local_lock);
}
