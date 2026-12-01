#include <threads.h>

static mtx_t guard;

int make_lock(mtx_t *lock);

int start(void)
{
    return make_lock(&guard);
}

void enter(void)
{
    (void)mtx_lock(&guard);
    (void)mtx_unlock(&guard);
}
