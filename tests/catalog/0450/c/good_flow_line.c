#include <stdlib.h>

char *line_reassigned(size_t size)
{
    char *buffer = aligned_alloc(64U, 64U);
    if (buffer == NULL) {
        return NULL;
    }
    buffer[0] = 'a';
    free(buffer);
    buffer = malloc(64U);
    if (buffer == NULL) {
        return NULL;
    }
    return realloc(buffer, size);
}
