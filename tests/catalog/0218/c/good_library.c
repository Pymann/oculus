#include <threads.h>

static mtx_t lock;
static thrd_t self;

int library(thrd_t worker)
{
    self = thrd_current();
    (void)mtx_init(&lock, mtx_plain);
    (void)mtx_lock(&lock);
    (void)mtx_unlock(&lock);
    mtx_destroy(&lock);
    return thrd_equal(self, worker);
}
