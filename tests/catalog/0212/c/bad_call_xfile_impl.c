#include <threads.h>
#include <time.h>

int xfile_lock_create(mtx_t *lock)
{
    return mtx_init(lock, mtx_plain);
}

int xfile_lock_within(mtx_t *lock, const struct timespec *until)
{
    return mtx_timedlock(lock, until);   /* xfile_flush passes a plain mutex */
}
