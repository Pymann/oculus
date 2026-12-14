#include <threads.h>

static mtx_t checked_lock;
static int checked_value;

int checked_try_set(int value)
{
    if (mtx_trylock(&checked_lock) != thrd_success) {
        return -1;
    }
    checked_value = value;
    (void)mtx_unlock(&checked_lock);
    return 0;
}
