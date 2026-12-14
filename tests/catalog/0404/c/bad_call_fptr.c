#include <threads.h>

typedef int (*fptr_lock_fn)(mtx_t *);

void fptr_finish(mtx_t *lock)
{
    fptr_lock_fn acquire = mtx_lock;
    (void)acquire(lock);
    mtx_destroy(lock);
}
