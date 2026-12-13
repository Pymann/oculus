#include <stdlib.h>
#include <threads.h>

static void helper_acquire(mtx_t *lock)
{
    if (mtx_lock(lock) != thrd_success) {
        abort();
    }
}

void helper_release_all(mtx_t *lock, int *count)
{
    helper_acquire(lock);
    *count = 0;
    mtx_destroy(lock);   /* helper_acquire left it locked */
}
