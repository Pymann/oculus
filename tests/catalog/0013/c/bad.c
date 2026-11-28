typedef struct queue_tag {
    int head;
    int tail;
} queue_t;

int length(const queue_t *queue)
{
    return queue->tail - queue->head;
}
