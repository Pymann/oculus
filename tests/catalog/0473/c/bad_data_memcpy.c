#include <stdlib.h>
#include <string.h>

char *memcpy_duplicate(const char *text)
{
    size_t length = strlen(text);
    char *copy = malloc(length);
    if (copy != NULL) {
        (void)memcpy(copy, text, length + 1U);   /* the string with its null */
    }
    return copy;
}
