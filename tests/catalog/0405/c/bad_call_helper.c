#include <threads.h>

struct helper_link { unsigned int up : 1; unsigned int busy : 1; };

static struct helper_link helper_state;

static void helper_mark_up(void)
{
    helper_state.up = 1U;
}

static int helper_monitor(void *argument)
{
    (void)argument;
    helper_mark_up();
    return 0;
}

static int helper_worker(void *argument)
{
    (void)argument;
    helper_state.busy = 1U;
    return 0;
}

void helper_run(void)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, helper_monitor, NULL);
    (void)thrd_create(&b, helper_worker, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}
