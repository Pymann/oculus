#include <threads.h>

static struct {
    cnd_t changed;
    mtx_t head_lock;
    mtx_t tail_lock;
    int count;
} field_queue;

void field_wait_item(void)
{
    (void)mtx_lock(&field_queue.head_lock);
    while (field_queue.count == 0) {
        (void)cnd_wait(&field_queue.changed, &field_queue.head_lock);
    }
    (void)mtx_unlock(&field_queue.head_lock);
}

void field_wait_room(void)
{
    (void)mtx_lock(&field_queue.tail_lock);
    while (field_queue.count == 16) {
        (void)cnd_wait(&field_queue.changed, &field_queue.tail_lock);
    }
    (void)mtx_unlock(&field_queue.tail_lock);
}
