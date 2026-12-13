#include <threads.h>
#include <time.h>

int branch_poll(int reentrant, const struct timespec *until)
{
    mtx_t lock;
    int result;
    if (reentrant != 0) {
        if (mtx_init(&lock, mtx_plain | mtx_recursive) != thrd_success) {
            return thrd_error;
        }
    } else {
        if (mtx_init(&lock, mtx_timed) != thrd_success) {
            return thrd_error;
        }
    }
    result = mtx_timedlock(&lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}
