#include <stdlib.h>
#include <string.h>

struct buffer {
    char *data;
    size_t size;
};

size_t field_copy_length(const char *text)
{
    struct buffer copy;
    copy.size = strlen(text) + 1U;
    copy.data = malloc(copy.size);
    (void)memcpy(copy.data, text, copy.size);
    free(copy.data);
    return copy.size;
}
