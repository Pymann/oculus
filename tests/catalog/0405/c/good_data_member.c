#include <threads.h>

/* the char member separates the two bit-fields: two memory locations */
struct member_flags { unsigned int ready : 1; char separator; unsigned int done : 1; };

static struct member_flags member_state;

static int member_producer(void *argument)
{
    (void)argument;
    member_state.ready = 1U;
    return 0;
}

static int member_consumer(void *argument)
{
    (void)argument;
    member_state.done = 1U;
    return 0;
}

void member_run(void)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, member_producer, NULL);
    (void)thrd_create(&b, member_consumer, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}
