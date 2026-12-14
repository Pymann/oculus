#include <threads.h>

static int total;

void branch_add(int threaded, int amount)
{
    mtx_t lock;
    if (threaded != 0) {
        if (mtx_init(&lock, mtx_plain) != thrd_success) {
            return;
        }
    }
    (void)mtx_lock(&lock);
    total += amount;
    (void)mtx_unlock(&lock);
    mtx_destroy(&lock);
}
