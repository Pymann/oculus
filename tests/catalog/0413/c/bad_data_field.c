#include <threads.h>

static struct {
    long requests;
    long errors;
} field_stats;

static int field_work(void *argument)
{
    (void)argument;
    field_stats.requests++;
    return 0;
}

void field_run(void)
{
    thrd_t first;
    thrd_t second;
    (void)thrd_create(&first, field_work, NULL);
    (void)thrd_create(&second, field_work, NULL);
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
}
