#include <threads.h>
#include <time.h>

int corr_poll(int bounded, const struct timespec *until)
{
    mtx_t lock;
    int result;
    if (mtx_init(&lock, bounded != 0 ? mtx_timed : mtx_plain) != thrd_success) {
        return thrd_error;
    }
    if (bounded != 0) {
        result = mtx_timedlock(&lock, until);
    } else {
        result = mtx_lock(&lock);
    }
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}
