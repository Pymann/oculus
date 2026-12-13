#include <threads.h>

static struct {
    mtx_t list_lock;
    mtx_t free_lock;
    int used;
} field_pool;

void field_take(void)
{
    (void)mtx_lock(&field_pool.list_lock);
    (void)mtx_lock(&field_pool.free_lock);
    field_pool.used++;
    (void)mtx_unlock(&field_pool.free_lock);
    (void)mtx_unlock(&field_pool.list_lock);
}

void field_give(void)
{
    (void)mtx_lock(&field_pool.free_lock);
    (void)mtx_lock(&field_pool.list_lock);
    field_pool.used--;
    (void)mtx_unlock(&field_pool.list_lock);
    (void)mtx_unlock(&field_pool.free_lock);
}
