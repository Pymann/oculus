#include <threads.h>

static mtx_t helper_lock;
static int helper_value;
static int helper_cached;

static void helper_refresh(void)
{
    (void)mtx_lock(&helper_lock);
    helper_cached = helper_value;
    (void)mtx_unlock(&helper_lock);
}

void helper_set(int value)
{
    (void)mtx_lock(&helper_lock);
    helper_value = value;
    (void)mtx_unlock(&helper_lock);
    helper_refresh();
}
