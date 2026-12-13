#include <threads.h>

#define MACRO_LOCKED_INC(counter) \
    do { (void)mtx_lock(&macro_lock); (counter)++; (void)mtx_unlock(&macro_lock); } while (0)

static mtx_t macro_lock;
static int macro_count;

void macro_bump(void)
{
    (void)mtx_lock(&macro_lock);
    MACRO_LOCKED_INC(macro_count);
    (void)mtx_unlock(&macro_lock);
}
