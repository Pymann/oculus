#include <threads.h>

struct pool {
    thrd_t worker;
    int running;
};

void field_shutdown(struct pool *pool)
{
    (void)thrd_join(pool->worker, NULL);
    pool->running = 0;
    (void)thrd_detach(pool->worker);
}
