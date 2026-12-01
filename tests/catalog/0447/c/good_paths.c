#include <stdlib.h>

struct node {
    struct node *next;
    int value;
};

void refill(char **slot);

/* freed on one path only: not reported */
int maybe_freed(int *items, int done)
{
    if (done) {
        free(items);
        return 0;
    }
    return items[0];
}

void release_list(struct node *head)
{
    while (head != NULL) {
        struct node *next = head->next;
        free(head);
        head = next;
    }
}

/* the address is passed on: the callee may store a new pointer */
void refilled(char *text)
{
    free(text);
    refill(&text);
    free(text);
}

void cleared(char *text)
{
    free(text);
    text = NULL;
    free(text);
}
