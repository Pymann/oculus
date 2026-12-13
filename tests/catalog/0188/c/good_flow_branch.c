#include <stdatomic.h>

int branch_start(int warm)
{
    atomic_int counter;
    if (warm) {
        atomic_init(&counter, 10);
    } else {
        atomic_init(&counter, 0);
    }
    return atomic_load(&counter);
}
