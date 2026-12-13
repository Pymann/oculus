#include <stdatomic.h>

static void prepare(atomic_int *value)
{
    atomic_init(value, 0);
}

int helper_prepared(void)
{
    atomic_int ready;
    prepare(&ready);
    return atomic_load(&ready);
}
