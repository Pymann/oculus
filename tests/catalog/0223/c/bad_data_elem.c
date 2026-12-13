#include <threads.h>

static mtx_t elem_locks[8];
static int elem_counts[8];

void elem_bump(unsigned int slot)
{
    (void)mtx_lock(&elem_locks[slot % 8u]);
    elem_counts[slot % 8u]++;
    (void)mtx_unlock(&elem_locks[(slot + 1u) % 8u]);
}
