#include <stdatomic.h>

int branch_start(int warm)
{
    atomic_int counter;
    if (warm) {
        atomic_init(&counter, 10);
    }
    return atomic_load(&counter);
}
