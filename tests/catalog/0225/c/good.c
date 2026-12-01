#include <threads.h>

static cnd_t changed;
static mtx_t lock;
static int ready;

void wait_ready(void)
{
    (void)mtx_lock(&lock);
    while (ready == 0) {
        (void)cnd_wait(&changed, &lock);
    }
    (void)mtx_unlock(&lock);
}
