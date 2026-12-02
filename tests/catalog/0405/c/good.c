#include <threads.h>

struct flags { unsigned int ready : 1; unsigned int : 0; unsigned int done : 1; };

static struct flags state;

static int producer(void *argument)
{
    (void)argument;
    state.ready = 1U;
    return 0;
}

static int consumer(void *argument)
{
    (void)argument;
    state.done = 1U;
    return 0;
}

void run(void)
{
    thrd_t first;
    thrd_t second;
    (void)thrd_create(&first, producer, NULL);
    (void)thrd_create(&second, consumer, NULL);
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
}
