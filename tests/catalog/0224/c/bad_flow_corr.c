#include <threads.h>

static mtx_t corr_lock;
static int corr_value;

void corr_update(int mode)
{
    if (mode > 0) {
        (void)mtx_lock(&corr_lock);
    }
    if (mode != 0) {
        (void)mtx_lock(&corr_lock);
        corr_value = mode;
        (void)mtx_unlock(&corr_lock);
    }
}
