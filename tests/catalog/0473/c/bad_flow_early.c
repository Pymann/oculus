#include <stdlib.h>
#include <string.h>

char *early_copy(const char *text)
{
    size_t length = strlen(text);
    char *copy = malloc(length);
    if (copy == NULL) {
        return NULL;
    }
    (void)strcpy(copy, text);
    return copy;
}
