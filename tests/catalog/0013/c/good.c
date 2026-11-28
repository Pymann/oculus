typedef struct {
    int head;
    int tail;
} queue_t;

int length(const queue_t *queue)
{
    return queue->tail - queue->head;
}
