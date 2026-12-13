#include <stddef.h>

struct checked_node {
    int value;
    struct checked_node *next;
};

int checked_sum(const struct checked_node *head)
{
    int sum = 0;
    const struct checked_node *node;
    for (node = head; node != NULL; node = node->next) {
        sum += node->value;
    }
    return sum;
}
