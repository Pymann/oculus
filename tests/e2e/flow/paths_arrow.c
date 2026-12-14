/* Fields behind a pointer are followed until a store through memory, a call
   into the project or a new value of the pointer. */
#include <stdlib.h>

struct holder {
    size_t length;
    char *buffer;
    struct holder *next;
};

void freed_field_used(struct holder *holder)
{
    free(holder->buffer);
    holder->length = 0U;
    holder->buffer[0] = '\0';
}

char field_tested_null(struct holder *holder)
{
    char first = 'x';
    if (holder->buffer == NULL) {
        first = 'y';
    }
    return (char)(first + holder->buffer[0]);
}

/* clean from here on */

void refresh(struct holder *holder);

void freed_then_refreshed(struct holder *holder)
{
    free(holder->buffer);
    refresh(holder);
    holder->buffer[0] = '\0';
}

void freed_then_set(struct holder *holder, char *fresh)
{
    free(holder->buffer);
    holder->buffer = fresh;
    holder->buffer[0] = '\0';
}

void release_all(struct holder *head)
{
    while (head != NULL) {
        struct holder *next = head->next;
        free(head->buffer);
        free(head);
        head = next;
    }
}

void other_holder(struct holder *first, struct holder *second)
{
    free(first->buffer);
    first = second;
    first->buffer[0] = '\0';
}

char *kept_in_field(struct holder *holder, size_t size)
{
    holder->buffer = malloc(size);
    return holder->buffer;
}
