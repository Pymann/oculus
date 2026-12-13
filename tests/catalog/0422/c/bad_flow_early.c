#include <stdlib.h>
#include <string.h>

char *early_copy(const char *text)
{
    size_t length = strlen(text);
    char *copy = malloc(length + 1U);
    if (length == 0U) {
        return copy;
    }
    (void)memcpy(copy, text, length + 1U);
    return copy;
}
