#include <threads.h>

static int elem_slots[4];

static int elem_work(void *argument)
{
    (void)argument;
    elem_slots[0] += 1;
    return 0;
}

void elem_run(void)
{
    thrd_t first;
    thrd_t second;
    (void)thrd_create(&first, elem_work, NULL);
    (void)thrd_create(&second, elem_work, NULL);
    (void)thrd_join(first, NULL);
    (void)thrd_join(second, NULL);
}
