#include <threads.h>

struct join_flags { unsigned int ready : 1; unsigned int done : 1; };

static struct join_flags join_state;

static int join_producer(void *argument)
{
    (void)argument;
    join_state.ready = 1U;
    return 0;
}

static int join_consumer(void *argument)
{
    (void)argument;
    join_state.done = 1U;
    return 0;
}

void join_run(void)
{
    thrd_t a;
    thrd_t b;
    if (thrd_create(&a, join_producer, NULL) != thrd_success) {
        return;
    }
    (void)thrd_join(a, NULL);   /* the first thread has ended */
    if (thrd_create(&b, join_consumer, NULL) == thrd_success) {
        (void)thrd_join(b, NULL);
    }
}
