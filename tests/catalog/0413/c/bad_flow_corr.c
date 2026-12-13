#include <threads.h>

static mtx_t corr_lock;
static int corr_value;

static int corr_work(void *argument)
{
    int locked = *(const int *)argument;
    if (locked) {
        (void)mtx_lock(&corr_lock);
    }
    corr_value++;
    if (locked) {
        (void)mtx_unlock(&corr_lock);
    }
    return 0;
}

void corr_run(void)
{
    static const int with_lock = 1;
    static const int without_lock = 0;
    thrd_t first;
    thrd_t second;
    (void)mtx_init(&corr_lock, mtx_plain);
    (void)thrd_create(&first, corr_work, (void *)&with_lock);
    (void)thrd_create(&second, corr_work, (void *)&without_lock);
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
}
