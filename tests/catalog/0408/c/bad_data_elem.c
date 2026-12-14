#include <threads.h>

static mtx_t elem_shards[2];

void elem_merge_up(void)
{
    (void)mtx_lock(&elem_shards[0]);
    (void)mtx_lock(&elem_shards[1]);
    (void)mtx_unlock(&elem_shards[1]);
    (void)mtx_unlock(&elem_shards[0]);
}

void elem_merge_down(void)
{
    (void)mtx_lock(&elem_shards[1]);
    (void)mtx_lock(&elem_shards[0]);
    (void)mtx_unlock(&elem_shards[0]);
    (void)mtx_unlock(&elem_shards[1]);
}
