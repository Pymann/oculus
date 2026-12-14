#include <threads.h>

struct alias_bits { unsigned int high : 4; unsigned int low : 4; };

static struct alias_bits alias_state;
static struct alias_bits *const alias_view = &alias_state;

static int alias_high(void *argument)
{
    (void)argument;
    alias_state.high = 7U;
    return 0;
}

static int alias_low(void *argument)
{
    (void)argument;
    alias_view->low = 3U;   /* the same object through a pointer */
    return 0;
}

void alias_run(void)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, alias_high, NULL);
    (void)thrd_create(&b, alias_low, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}
