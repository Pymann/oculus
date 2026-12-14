#include <threads.h>

static mtx_t early_lock;
static int early_count;

int early_take(int limit)
{
    if (mtx_trylock(&early_lock) != thrd_success) {
        return -1;
    }
    if (early_count >= limit) {
        return -2;
    }
    early_count++;
    (void)mtx_unlock(&early_lock);
    return 0;
}
