#include <threads.h>

struct field_queue {
    mtx_t head_lock;
    mtx_t tail_lock;
    int head;
    int tail;
};

void field_advance(struct field_queue *queue)
{
    (void)mtx_lock(&queue->head_lock);
    queue->head++;
    (void)mtx_unlock(&queue->tail_lock);
}
