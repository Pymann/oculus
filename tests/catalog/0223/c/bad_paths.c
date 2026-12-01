#include <threads.h>

static mtx_t lock;
static int value;

void maybe_locked(int flag)
{
    if (flag) {
        (void)mtx_lock(&lock);
    }
    value = 1;
    (void)mtx_unlock(&lock);
}

void twice(void)
{
    (void)mtx_lock(&lock);
    value = 2;
    (void)mtx_unlock(&lock);
    (void)mtx_unlock(&lock);
}
