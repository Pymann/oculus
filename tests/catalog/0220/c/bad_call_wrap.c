#include <threads.h>

static int total;

static int lock_create(mtx_t *lock, int threaded)
{
    if (threaded == 0) {
        return thrd_success;   /* single threaded: no lock needed */
    }
    return mtx_init(lock, mtx_plain);
}

int wrap_add(int threaded, int amount)
{
    mtx_t lock;
    if (lock_create(&lock, threaded) != thrd_success) {
        return -1;
    }
    (void)mtx_lock(&lock);
    total += amount;
    (void)mtx_unlock(&lock);
    return 0;
}
