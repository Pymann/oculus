#include <threads.h>

static mtx_t elem_buckets[16];

void elem_drop_bucket(unsigned int hash)
{
    unsigned int index = hash % 16U;
    (void)mtx_lock(&elem_buckets[index]);
    mtx_destroy(&elem_buckets[index]);
}
