#include <threads.h>

static mtx_t branch_cache;
static mtx_t branch_index;

void branch_insert(int key)
{
    (void)mtx_lock(&branch_cache);
    if (key > 0) {
        (void)mtx_lock(&branch_index);
        (void)mtx_unlock(&branch_index);
    }
    (void)mtx_unlock(&branch_cache);
}

void branch_rebuild(void)
{
    (void)mtx_lock(&branch_index);
    (void)mtx_lock(&branch_cache);
    (void)mtx_unlock(&branch_cache);
    (void)mtx_unlock(&branch_index);
}
