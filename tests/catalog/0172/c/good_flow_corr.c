#include <stdlib.h>
#include <string.h>

size_t corr_length(const char *text, int copy_first)
{
    char *copy = NULL;
    const char *source = text;
    size_t length;
    if (copy_first) {
        copy = malloc(strlen(text) + 1U);
        if (copy == NULL) {
            return 0U;
        }
        (void)strcpy(copy, text);
        source = copy;
    }
    length = strlen(source);
    if (copy_first) {
        free(copy);
    }
    return length;
}
