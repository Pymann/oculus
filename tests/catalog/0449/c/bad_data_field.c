#include <stdlib.h>

struct field_payload {
    char name[32];
    long size;
};

struct field_node {
    struct field_node *next;
    struct field_payload *payload;
};

int field_attach(struct field_node *node)
{
    node->payload = malloc(sizeof node->payload);
    return (node->payload == NULL) ? -1 : 0;
}
