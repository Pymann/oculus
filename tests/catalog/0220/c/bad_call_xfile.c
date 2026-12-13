#include <threads.h>

int xfile_lock_create(mtx_t *lock, int threaded);
void xfile_locked_add(mtx_t *lock, int *target, int amount);

static int total;

int xfile_add(int threaded, int amount)
{
    mtx_t lock;
    if (xfile_lock_create(&lock, threaded) != thrd_success) {
        return -1;
    }
    (void)mtx_lock(&lock);
    total += amount;
    (void)mtx_unlock(&lock);
    return 0;
}

int xfile_sum(int first, int second)
{
    mtx_t lock;
    int sum = first;
    xfile_locked_add(&lock, &sum, second);
    return sum;
}
