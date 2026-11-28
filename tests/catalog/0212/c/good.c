#include <threads.h>
#include <time.h>

static int try_for(const struct timespec *until)
{
    mtx_t lock = { 0 };
    int result = thrd_error;
    (void)mtx_init(&lock, mtx_timed);
    result = mtx_timedlock(&lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}
