#include <stdlib.h>

struct node {
    struct node *next;
    int value;
};

void consume(void *data);

int read_after(struct node *head)
{
    free(head);
    return head->value;
}

void free_twice(char *text)
{
    free(text);
    free(text);
}

void pass_on(char *text)
{
    free(text);
    consume(text);
}

struct node *advance(struct node *head)
{
    free(head);
    return head->next;
}
