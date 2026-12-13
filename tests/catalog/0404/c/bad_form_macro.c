#include <threads.h>

#define CRITICAL_BEGIN(m) (void)mtx_lock(m)
#define CRITICAL_END(m) (void)mtx_unlock(m)

static mtx_t macro_lock;
static int macro_value;

void macro_stop(void)
{
    CRITICAL_BEGIN(&macro_lock);
    macro_value = 0;
    mtx_destroy(&macro_lock);   /* CRITICAL_END is missing */
}
