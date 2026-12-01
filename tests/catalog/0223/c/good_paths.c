#include <threads.h>

static mtx_t lock;
static cnd_t ready;
static int value;

void wait_ready(void)
{
    (void)mtx_lock(&lock);
    while (value == 0) {
        (void)cnd_wait(&ready, &lock);
    }
    (void)mtx_unlock(&lock);
}

void add_all(int count)
{
    int index;
    for (index = 0; index < count; ++index) {
        (void)mtx_lock(&lock);
        value += index;
        (void)mtx_unlock(&lock);
    }
}

void update(mtx_t *guard)
{
    (void)mtx_lock(guard);
    value = 3;
    (void)mtx_unlock(guard);
}
