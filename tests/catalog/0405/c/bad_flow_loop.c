#include <threads.h>

struct loop_counters { unsigned int sent : 4; unsigned int received : 4; };

static struct loop_counters loop_state;

static int loop_sender(void *argument)
{
    int i;
    (void)argument;
    for (i = 0; i < 10; i++) {
        loop_state.sent = (unsigned int)i;
    }
    return 0;
}

static int loop_receiver(void *argument)
{
    int i;
    (void)argument;
    for (i = 0; i < 10; i++) {
        loop_state.received = (unsigned int)i;
    }
    return 0;
}

void loop_run(void)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, loop_sender, NULL);
    (void)thrd_create(&b, loop_receiver, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}
