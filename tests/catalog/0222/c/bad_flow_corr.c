#include <threads.h>

static mtx_t corr_lock;
static int corr_value;

void corr_update(int shared, int keep)
{
    if (shared) {
        (void)mtx_lock(&corr_lock);
    }
    corr_value++;
    if (shared && !keep) {
        (void)mtx_unlock(&corr_lock);
    }
}
