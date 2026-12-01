#include <threads.h>

int local_only(void)
{
    mtx_t guard;                              /* never leaves, no thread */
    if (mtx_init(&guard, mtx_plain) != thrd_success) {
        return 1;
    }
    (void)mtx_lock(&guard);
    (void)mtx_unlock(&guard);
    mtx_destroy(&guard);
    return 0;
}
