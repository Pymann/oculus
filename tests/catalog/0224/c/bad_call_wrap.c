#include <threads.h>

static mtx_t wrap_lock;
static int wrap_value;

static void wrap_acquire(mtx_t *guard)
{
    if (mtx_lock(guard) != thrd_success) {
        thrd_exit(1);
    }
}

void wrap_set(int value)
{
    wrap_acquire(&wrap_lock);
    wrap_value = value;
    wrap_acquire(&wrap_lock);
    wrap_value++;
    (void)mtx_unlock(&wrap_lock);
}
