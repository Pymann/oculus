#include <threads.h>

static mtx_t elem_locks[4];
static int elem_buckets[4];

int elem_add(unsigned int key, int amount)
{
    unsigned int slot = key % 4u;
    (void)mtx_lock(&elem_locks[slot]);
    if (amount < 0) {
        return -1;
    }
    elem_buckets[slot] += amount;
    (void)mtx_unlock(&elem_locks[slot]);
    return 0;
}
