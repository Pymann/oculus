#include <threads.h>

cnd_t xfile_changed;
int xfile_ready;
static mtx_t xfile_lock;

void xfile_wait_there(void)
{
    (void)mtx_lock(&xfile_lock);
    while (xfile_ready == 0) {
        (void)cnd_wait(&xfile_changed, &xfile_lock);
    }
    (void)mtx_unlock(&xfile_lock);
}
