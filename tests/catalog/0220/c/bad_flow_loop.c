#include <threads.h>

static int total;

void loop_add(int attempts, int amount)
{
    mtx_t lock;
    int attempt;
    for (attempt = 0; attempt < attempts; ++attempt) {
        if (mtx_init(&lock, mtx_plain) == thrd_success) {
            break;
        }
    }
    (void)mtx_lock(&lock);
    total += amount;
    (void)mtx_unlock(&lock);
    mtx_destroy(&lock);
}
