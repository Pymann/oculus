#include <threads.h>

static mtx_t corr_lock;
static int corr_value;

static int corr_prepare(int value)
{
    return value < 0 ? 0 : value;
}

void corr_store(int value, int fast)
{
    if (fast) {
        (void)mtx_lock(&corr_lock);
    }
    if (!fast) {
        value = corr_prepare(value);
        (void)mtx_lock(&corr_lock);
    }
    corr_value = value;
    (void)mtx_unlock(&corr_lock);
}
