#include <threads.h>

static mtx_t guard;
static cnd_t ready;
static int done;

int start(void)
{
    return mtx_init(&guard, mtx_plain) == thrd_success ? 0 : -1;
}

void finish(void)
{
    (void)mtx_lock(&guard);
    done = 1;
    (void)cnd_signal(&ready);
    (void)mtx_unlock(&guard);
}
