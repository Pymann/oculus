#include <threads.h>

static mtx_t local_lock;
static cnd_t local_grown;
static long local_size;

void local_wait_growth(long amount)
{
    long target;
    (void)mtx_lock(&local_lock);
    target = local_size + amount;
    while (local_size < target) {
        (void)cnd_wait(&local_grown, &local_lock);
    }
    (void)mtx_unlock(&local_lock);
}

void local_grow(long amount)
{
    (void)mtx_lock(&local_lock);
    local_size += amount;
    (void)cnd_signal(&local_grown);
    (void)mtx_unlock(&local_lock);
}
