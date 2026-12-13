#include <threads.h>

mtx_t xfile_lock;
cnd_t xfile_state;
int xfile_connected;
int xfile_closing;

void xfile_wait_closing(void)
{
    (void)mtx_lock(&xfile_lock);
    while (xfile_closing == 0) {
        (void)cnd_wait(&xfile_state, &xfile_lock);
    }
    (void)mtx_unlock(&xfile_lock);
}

void xfile_on_close(void)
{
    (void)mtx_lock(&xfile_lock);
    xfile_closing = 1;
    (void)cnd_signal(&xfile_state);
    (void)mtx_unlock(&xfile_lock);
}
