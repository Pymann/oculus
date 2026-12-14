#include <threads.h>
#include <time.h>

int xfile_lock_create(mtx_t *lock);
int xfile_lock_within(mtx_t *lock, const struct timespec *until);

int xfile_poll(const struct timespec *until)
{
    mtx_t lock;
    int result;
    if (xfile_lock_create(&lock) != thrd_success) {
        return thrd_error;
    }
    result = mtx_timedlock(&lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}

int xfile_flush(const struct timespec *until)
{
    mtx_t lock;
    int result;
    if (mtx_init(&lock, mtx_plain) != thrd_success) {
        return thrd_error;
    }
    result = xfile_lock_within(&lock, until);
    if (result == thrd_success) {
        (void)mtx_unlock(&lock);
    }
    mtx_destroy(&lock);
    return result;
}
