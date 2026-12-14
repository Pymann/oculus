#include <stdatomic.h>

int elem_slot(void)
{
    atomic_int slots[4];
    atomic_init(&slots[0], 0);
    return atomic_load(&slots[1]);
}
