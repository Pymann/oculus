#include <threads.h>

struct distinct_flags { unsigned int ready : 1; unsigned int done : 1; };

static struct distinct_flags distinct_first;
static struct distinct_flags distinct_second;

static int distinct_producer(void *argument)
{
    (void)argument;
    distinct_first.ready = 1U;
    return 0;
}

static int distinct_consumer(void *argument)
{
    (void)argument;
    distinct_second.done = 1U;   /* another object */
    return 0;
}

void distinct_run(void)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, distinct_producer, NULL);
    (void)thrd_create(&b, distinct_consumer, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}
