#include <threads.h>
#include <time.h>

int alias_poll(const struct timespec *until)
{
    mtx_t lock;
    mtx_t *guard = &lock;
    int result;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return thrd_error;
    }
    result = mtx_timedlock(guard, until);
    if (result == thrd_success) {
        (void)mtx_unlock(guard);
    }
    mtx_destroy(&lock);
    return result;
}
