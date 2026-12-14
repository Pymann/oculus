#include <threads.h>

static void locked_add(mtx_t *lock, int *target, int amount)
{
    (void)mtx_lock(lock);
    *target += amount;
    (void)mtx_unlock(lock);
}

int helper_sum(const int *values, int count)
{
    mtx_t lock;
    int sum = 0;
    int index;
    for (index = 0; index < count; ++index) {
        locked_add(&lock, &sum, values[index]);
    }
    return sum;
}
