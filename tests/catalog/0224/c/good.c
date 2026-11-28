#include <threads.h>

struct counter {
    mtx_t lock;
    int value;
};

static void bump_locked(struct counter *counter)
{
    counter->value++;
}

static void bump_twice(struct counter *counter)
{
    (void)mtx_lock(&counter->lock);
    bump_locked(counter);
    bump_locked(counter);
    (void)mtx_unlock(&counter->lock);
}
