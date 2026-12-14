#include <threads.h>
#include <time.h>

int branch_poll(int reentrant, const struct timespec *until)
{
    mtx_t lock;
    int status;
    int result;
    if (reentrant != 0) {
        status = mtx_init(&lock, mtx_timed | mtx_recursive);
    } else {
        status = mtx_init(&lock, mtx_timed);
    }
    if (status != thrd_success) {
        return thrd_error;
    }
    result = mtx_timedlock(&lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}
