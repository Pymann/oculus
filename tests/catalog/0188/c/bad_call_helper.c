#include <stdatomic.h>

static int peek(atomic_int *value)
{
    return atomic_load(value);
}

int helper_peek(void)
{
    atomic_int ready;
    return peek(&ready);
}
