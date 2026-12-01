#include <threads.h>

static _Thread_local mtx_t per_thread;

void share(mtx_t **out)
{
    static cnd_t ready;
    mtx_t local;
    (void)mtx_init(&local, mtx_plain);
    *out = &local;
    (void)ready;
    (void)per_thread;
}
