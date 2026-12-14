#include <threads.h>

static int total;

void corr_add(int threaded, int amount)
{
    mtx_t lock;
    int locked = 0;
    if (threaded != 0 && mtx_init(&lock, mtx_plain) == thrd_success) {
        locked = 1;
    }
    if (locked != 0) {
        (void)mtx_lock(&lock);
    }
    total += amount;
    if (locked != 0) {
        (void)mtx_unlock(&lock);
        mtx_destroy(&lock);
    }
}
