#include <threads.h>

mtx_t xfile_lock;
int xfile_size;
static int xfile_cached;

void xfile_refresh(void)
{
    (void)mtx_lock(&xfile_lock);
    xfile_cached = xfile_size;
    (void)mtx_unlock(&xfile_lock);
}
