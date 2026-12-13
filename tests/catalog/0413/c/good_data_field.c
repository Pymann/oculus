#include <threads.h>

static mtx_t field_lock;
static struct {
    long requests;
    long errors;
} field_stats;

static int field_work(void *argument)
{
    (void)argument;
    (void)mtx_lock(&field_lock);
    field_stats.requests++;
    (void)mtx_unlock(&field_lock);
    return 0;
}

long field_run(void)
{
    thrd_t first;
    thrd_t second;
    (void)mtx_init(&field_lock, mtx_plain);
    (void)thrd_create(&first, field_work, NULL);
    (void)thrd_create(&second, field_work, NULL);
    (void)mtx_lock(&field_lock);
    field_stats.errors = 0;
    (void)mtx_unlock(&field_lock);
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
    return field_stats.requests;
}
