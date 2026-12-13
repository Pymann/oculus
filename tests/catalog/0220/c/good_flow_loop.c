#include <threads.h>

static int total;

int loop_add(int attempts, int amount)
{
    mtx_t lock;
    int ready = 0;
    int attempt;
    for (attempt = 0; attempt < attempts && ready == 0; ++attempt) {
        if (mtx_init(&lock, mtx_plain) == thrd_success) {
            ready = 1;
        }
    }
    if (ready == 0) {
        return -1;
    }
    (void)mtx_lock(&lock);
    total += amount;
    (void)mtx_unlock(&lock);
    mtx_destroy(&lock);
    return 0;
}
