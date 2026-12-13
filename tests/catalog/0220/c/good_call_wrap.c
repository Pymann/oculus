#include <threads.h>

static int total;

static int lock_create(mtx_t *lock)
{
    return mtx_init(lock, mtx_plain);
}

int wrap_add(int amount)
{
    mtx_t lock;
    if (lock_create(&lock) != thrd_success) {
        return -1;
    }
    (void)mtx_lock(&lock);
    total += amount;
    (void)mtx_unlock(&lock);
    mtx_destroy(&lock);
    return 0;
}
