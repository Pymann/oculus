#include <threads.h>

/* plain members, not bit-fields: each is its own memory location */
struct plain_flags { unsigned char ready; unsigned char done; };

static struct plain_flags plain_state;

static int plain_producer(void *argument)
{
    (void)argument;
    plain_state.ready = 1U;
    return 0;
}

static int plain_consumer(void *argument)
{
    (void)argument;
    plain_state.done = 1U;
    return 0;
}

void plain_run(void)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, plain_producer, NULL);
    (void)thrd_create(&b, plain_consumer, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}
