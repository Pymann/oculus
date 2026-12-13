#include <threads.h>

struct elem_slot { unsigned int used : 1; unsigned int locked : 1; };

static struct elem_slot elem_slots[8];

static int elem_allocate(void *argument)
{
    (void)argument;
    elem_slots[3].used = 1U;
    return 0;
}

static int elem_pin(void *argument)
{
    (void)argument;
    elem_slots[3].locked = 1U;
    return 0;
}

void elem_run(void)
{
    thrd_t a;
    thrd_t b;
    (void)thrd_create(&a, elem_allocate, NULL);
    (void)thrd_create(&b, elem_pin, NULL);
    (void)thrd_join(a, NULL);
    (void)thrd_join(b, NULL);
}
