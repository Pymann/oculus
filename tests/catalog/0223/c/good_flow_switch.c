#include <threads.h>

static mtx_t switch_first;
static mtx_t switch_second;
static int switch_value;

void switch_set(int which, int value)
{
    mtx_t *guard;
    switch (which) {
    case 0:
        guard = &switch_first;
        break;
    default:
        guard = &switch_second;
        break;
    }
    (void)mtx_lock(guard);
    switch_value = value;
    (void)mtx_unlock(guard);
}
