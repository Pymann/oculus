typedef struct node {
    struct node *next;
    int value;
} node_t;

int second(const node_t *list)
{
    return list->next->value;
}
