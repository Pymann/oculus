#include <threads.h>

static mtx_t corr_lock;
static int corr_value;

void corr_step(int locked)
{
    if (locked) {
        (void)mtx_lock(&corr_lock);
    }
    corr_value++;
    locked = corr_value > 10;
    if (locked) {
        (void)mtx_unlock(&corr_lock);
    }
}
