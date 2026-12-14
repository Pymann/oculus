#include <threads.h>

static mtx_t corr_lock;
static int corr_value;

void corr_update(int shared)
{
    if (shared) {
        (void)mtx_lock(&corr_lock);
    }
    corr_value++;
    if (shared) {
        (void)mtx_unlock(&corr_lock);
    }
}
