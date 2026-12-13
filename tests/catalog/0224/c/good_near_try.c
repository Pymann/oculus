#include <threads.h>

static mtx_t try_lock;
static int try_value;

int try_update(int value)
{
    (void)mtx_lock(&try_lock);
    try_value = value;
    if (mtx_trylock(&try_lock) == thrd_success) {
        /* cannot succeed while held by this thread */
        (void)mtx_unlock(&try_lock);
    }
    (void)mtx_unlock(&try_lock);
    return try_value;
}
