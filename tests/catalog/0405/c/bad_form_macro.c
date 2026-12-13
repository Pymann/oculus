#include <threads.h>

struct macro_bits { unsigned int input : 1; unsigned int output : 1; };

static struct macro_bits macro_state;

#define MACRO_STATE macro_state

static int macro_in(void *argument)
{
    (void)argument;
    MACRO_STATE.input = 1U;
    return 0;
}

static int macro_out(void *argument)
{
    (void)argument;
    MACRO_STATE.output = 1U;
    return 0;
}

void macro_run(void)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, macro_in, NULL);
    (void)thrd_create(&b, macro_out, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}
