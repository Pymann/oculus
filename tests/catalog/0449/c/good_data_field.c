#include <stdlib.h>

struct field_body {
    char name[32];
    long size;
};

struct field_link {
    struct field_link *next;
    struct field_body *body;
};

int field_fill(struct field_link *link)
{
    link->body = malloc(sizeof *link->body);
    return (link->body == NULL) ? -1 : 0;
}
