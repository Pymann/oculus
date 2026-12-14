#include <threads.h>

#define MACRO_RELEASE(guard) ((void)mtx_unlock(guard))

static mtx_t macro_lock;
static int macro_level;

int macro_raise(int amount)
{
    if (amount <= 0) {
        MACRO_RELEASE(&macro_lock);
        return -1;
    }
    (void)mtx_lock(&macro_lock);
    macro_level += amount;
    MACRO_RELEASE(&macro_lock);
    return 0;
}
