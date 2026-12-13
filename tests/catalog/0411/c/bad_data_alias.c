#include <threads.h>

static mtx_t alias_lock;
static cnd_t alias_cond;
static int alias_phase;

void alias_wait_phase(int phase)
{
    (void)mtx_lock(&alias_lock);
    while (alias_phase < phase) {
        (void)cnd_wait(&alias_cond, &alias_lock);
    }
    (void)mtx_unlock(&alias_lock);
}

void alias_next_phase(void)
{
    cnd_t *wake = &alias_cond;
    (void)mtx_lock(&alias_lock);
    alias_phase++;
    (void)cnd_signal(wake);
    (void)mtx_unlock(&alias_lock);
}
