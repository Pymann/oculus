#include <stdlib.h>
#include <threads.h>

struct field_queue {
    mtx_t lock;
    int *items;
};

void field_queue_free(struct field_queue *queue)
{
    (void)mtx_lock(&queue->lock);
    free(queue->items);
    queue->items = NULL;
    mtx_destroy(&queue->lock);
}
