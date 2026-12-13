#include <threads.h>

#define MACRO_WAIT_READY(guard) \
    do { while (macro_ready == 0) { (void)cnd_wait(&macro_changed, (guard)); } } while (0)

static cnd_t macro_changed;
static mtx_t macro_first;
static mtx_t macro_second;
static int macro_ready;

void macro_wait_first(void)
{
    (void)mtx_lock(&macro_first);
    MACRO_WAIT_READY(&macro_first);
    (void)mtx_unlock(&macro_first);
}

void macro_wait_second(void)
{
    (void)mtx_lock(&macro_second);
    MACRO_WAIT_READY(&macro_second);
    (void)mtx_unlock(&macro_second);
}
