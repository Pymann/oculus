#include <threads.h>

static mtx_t macro_lock;
static cnd_t macro_cond;
static int macro_tokens;
static int macro_stopped;

#define WAIT_UNTIL(predicate) \
    while (!(predicate)) { (void)cnd_wait(&macro_cond, &macro_lock); }

void macro_wait_token(void)
{
    (void)mtx_lock(&macro_lock);
    WAIT_UNTIL(macro_tokens > 0)
    macro_tokens--;
    (void)mtx_unlock(&macro_lock);
}

void macro_wait_stop(void)
{
    (void)mtx_lock(&macro_lock);
    WAIT_UNTIL(macro_stopped != 0)
    (void)mtx_unlock(&macro_lock);
}

void macro_add_token(void)
{
    (void)mtx_lock(&macro_lock);
    macro_tokens++;
    (void)cnd_signal(&macro_cond);
    (void)mtx_unlock(&macro_lock);
}
