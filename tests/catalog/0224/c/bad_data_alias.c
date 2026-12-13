#include <threads.h>

static mtx_t alias_lock;
static int alias_value;

void alias_double(void)
{
    mtx_t *guard = &alias_lock;
    (void)mtx_lock(&alias_lock);
    alias_value *= 2;
    (void)mtx_lock(guard);
    alias_value++;
    (void)mtx_unlock(guard);
}
