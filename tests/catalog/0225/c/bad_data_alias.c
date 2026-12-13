#include <threads.h>

static cnd_t alias_changed;
static mtx_t alias_first;
static mtx_t alias_second;
static int alias_ready;

void alias_wait_first(void)
{
    (void)mtx_lock(&alias_first);
    while (alias_ready == 0) {
        (void)cnd_wait(&alias_changed, &alias_first);
    }
    (void)mtx_unlock(&alias_first);
}

void alias_wait_other(void)
{
    mtx_t *guard = &alias_second;
    (void)mtx_lock(guard);
    while (alias_ready == 0) {
        (void)cnd_wait(&alias_changed, guard);
    }
    (void)mtx_unlock(guard);
}
