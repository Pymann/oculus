#include <threads.h>

static mtx_t lock;
static int value;

void reset(void)
{
    (void)mtx_lock(&lock);
    value = 0;
    (void)mtx_unlock(&lock);
}
