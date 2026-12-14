#include <stdlib.h>

struct field_holder {
    size_t length;
    char *buffer;
};

void field_reset(struct field_holder *holder)
{
    free(holder->buffer);
    holder->length = 0U;
    holder->buffer[0] = '\0';
}
