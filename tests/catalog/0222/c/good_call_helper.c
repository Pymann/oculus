#include <threads.h>

static mtx_t helper_lock;
static int helper_count;

static int helper_finish(int result)
{
    (void)mtx_unlock(&helper_lock);
    return result;
}

int helper_take(void)
{
    (void)mtx_lock(&helper_lock);
    if (helper_count == 0) {
        return helper_finish(-1);
    }
    helper_count--;
    return helper_finish(0);
}
