#include <threads.h>

extern mtx_t xfile_lock;
extern cnd_t xfile_state;
extern int xfile_connected;
extern int xfile_closing;

void xfile_wait_connected(void)
{
    (void)mtx_lock(&xfile_lock);
    while (xfile_connected == 0) {
        (void)cnd_wait(&xfile_state, &xfile_lock);
    }
    (void)mtx_unlock(&xfile_lock);
}

void xfile_on_connect(void)
{
    (void)mtx_lock(&xfile_lock);
    xfile_connected = 1;
    (void)cnd_signal(&xfile_state);
    (void)mtx_unlock(&xfile_lock);
}
