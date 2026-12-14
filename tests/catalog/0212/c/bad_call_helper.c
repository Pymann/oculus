#include <threads.h>
#include <time.h>

static int lock_before(mtx_t *lock, const struct timespec *until)
{
    return mtx_timedlock(lock, until);
}

int helper_poll(const struct timespec *until)
{
    mtx_t lock;
    int result;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return thrd_error;
    }
    result = lock_before(&lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}
