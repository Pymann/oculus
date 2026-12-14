#include <stdlib.h>

struct loop_node {
    struct loop_node *next;
    int value;
};

void loop_release(struct loop_node *head)
{
    struct loop_node *node;
    for (node = head; node != NULL; node = node->next) {
        free(node);
    }
}
