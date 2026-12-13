#include <threads.h>

extern mtx_t xfile_lock;
extern int xfile_size;
void xfile_refresh(void);

void xfile_grow(int amount)
{
    (void)mtx_lock(&xfile_lock);
    xfile_size += amount;
    xfile_refresh();
    (void)mtx_unlock(&xfile_lock);
}
