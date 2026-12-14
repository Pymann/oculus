#include <threads.h>
#include <time.h>

typedef int (*acquire_fn)(mtx_t *restrict, const struct timespec *restrict);

int fptr_poll(const struct timespec *until)
{
    mtx_t lock;
    acquire_fn acquire = mtx_timedlock;
    int result;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return thrd_error;
    }
    result = acquire(&lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}
