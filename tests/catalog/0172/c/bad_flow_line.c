#include <stdlib.h>
#include <string.h>

size_t line_measure(const char *text)
{
    char *copy = malloc(strlen(text) + 1U);
    if (copy == NULL) {
        return 0U;
    }
    (void)strcpy(copy, text);
    return strlen(copy);
}
