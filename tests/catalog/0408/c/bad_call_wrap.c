#include <stdlib.h>
#include <threads.h>

static mtx_t wrap_config;
static mtx_t wrap_log;

static void wrap_lock(mtx_t *lock)
{
    if (mtx_lock(lock) != thrd_success) {
        abort();
    }
}

void wrap_reload(void)
{
    wrap_lock(&wrap_config);
    wrap_lock(&wrap_log);
    (void)mtx_unlock(&wrap_log);
    (void)mtx_unlock(&wrap_config);
}

void wrap_rotate(void)
{
    wrap_lock(&wrap_log);
    wrap_lock(&wrap_config);
    (void)mtx_unlock(&wrap_config);
    (void)mtx_unlock(&wrap_log);
}
