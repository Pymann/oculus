#include <threads.h>
#include <time.h>

static mtx_t table_lock;
static int table_size;

int global_setup(void)
{
    return mtx_init(&table_lock, mtx_plain);
}

int global_grow(const struct timespec *until)
{
    if (mtx_timedlock(&table_lock, until) != thrd_success) {
        return -1;
    }
    table_size *= 2;
    (void)mtx_unlock(&table_lock);
    return 0;
}
