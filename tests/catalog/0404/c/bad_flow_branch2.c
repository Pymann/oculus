#include <threads.h>

void branch2_retire(mtx_t *lock, int *users)
{
    if (mtx_trylock(lock) == thrd_success) {
        *users = 0;   /* locked on this path, not released */
    }
    mtx_destroy(lock);
}
