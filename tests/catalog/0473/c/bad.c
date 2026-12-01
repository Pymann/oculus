#include <stdlib.h>
#include <string.h>

char *duplicate(const char *text)
{
    char *copy = malloc(strlen(text));
    if (copy != NULL) {
        (void)strcpy(copy, text);
    }
    return copy;
}
