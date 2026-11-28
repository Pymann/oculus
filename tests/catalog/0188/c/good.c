#include <stdatomic.h>

static int start(void)
{
    atomic_int counter;
    atomic_int ready = 1;
    atomic_init(&counter, 0);
    return atomic_load(&counter) + atomic_load(&ready);
}
