#include <threads.h>

struct field_queue {
    mtx_t lock;
    int head;
    int tail;
    int slots[8];
};

int field_push(struct field_queue *queue, int item)
{
    (void)mtx_lock(&queue->lock);
    if ((queue->tail + 1) % 8 == queue->head) {
        return -1;
    }
    queue->slots[queue->tail] = item;
    queue->tail = (queue->tail + 1) % 8;
    (void)mtx_unlock(&queue->lock);
    return 0;
}
