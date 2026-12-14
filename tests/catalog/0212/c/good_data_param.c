#include <threads.h>
#include <time.h>

int param_poll(mtx_t *lock, const struct timespec *until)
{
    int result = mtx_timedlock(lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(lock);
    }
    return result;
}
