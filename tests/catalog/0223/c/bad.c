#include <threads.h>

static mtx_t lock;
static int value;

void reset(void)
{
    value = 0;
    (void)mtx_unlock(&lock);
}
