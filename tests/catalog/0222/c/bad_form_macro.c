#include <threads.h>

#define MACRO_LOCK() ((void)mtx_lock(&macro_lock))
#define MACRO_UNLOCK() ((void)mtx_unlock(&macro_lock))

static mtx_t macro_lock;
static int macro_total;

int macro_add(int amount)
{
    MACRO_LOCK();
    if (macro_total + amount > 1000) {
        return -1;
    }
    macro_total += amount;
    MACRO_UNLOCK();
    return 0;
}
