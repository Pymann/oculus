#include <stdlib.h>
#include <string.h>

char *plusone_duplicate(const char *text)
{
    size_t length = strlen(text);
    char *copy = malloc(length + 1U);
    if (copy != NULL) {
        (void)memcpy(copy, text, length);
        copy[length] = '\0';
    }
    return copy;
}
