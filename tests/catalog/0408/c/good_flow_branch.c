#include <threads.h>

static mtx_t gbranch_cache;
static mtx_t gbranch_index;

void gbranch_insert(int key)
{
    (void)mtx_lock(&gbranch_cache);
    if (key > 0) {
        (void)mtx_lock(&gbranch_index);
        (void)mtx_unlock(&gbranch_index);
    }
    (void)mtx_unlock(&gbranch_cache);
}

void gbranch_rebuild(void)
{
    (void)mtx_lock(&gbranch_cache);   /* the same order: cache, then index */
    (void)mtx_lock(&gbranch_index);
    (void)mtx_unlock(&gbranch_index);
    (void)mtx_unlock(&gbranch_cache);
}
