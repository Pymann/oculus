#include <threads.h>

#define MACRO_COUNT(counter) ((counter) += 1)

static unsigned long macro_events;

static int macro_work(void *argument)
{
    (void)argument;
    MACRO_COUNT(macro_events);
    return 0;
}

void macro_run(void)
{
    thrd_t first;
    thrd_t second;
    (void)thrd_create(&first, macro_work, NULL);
    (void)thrd_create(&second, macro_work, NULL);
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
}
