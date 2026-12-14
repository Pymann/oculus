#include <threads.h>
#include <time.h>

static int lock_create(mtx_t *lock)
{
    return mtx_init(lock, mtx_timed);
}

int wrap_poll(const struct timespec *until)
{
    mtx_t lock;
    int result;
    if (lock_create(&lock) != thrd_success) {
        return thrd_error;
    }
    result = mtx_timedlock(&lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}
