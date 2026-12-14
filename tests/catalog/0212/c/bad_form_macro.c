#include <threads.h>
#include <time.h>

#define LOCK_WITHIN(lock, until) mtx_timedlock((lock), (until))

int macro_poll(const struct timespec *until)
{
    mtx_t lock;
    int result;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return thrd_error;
    }
    result = LOCK_WITHIN(&lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}
