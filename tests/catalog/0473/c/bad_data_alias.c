#include <stdlib.h>
#include <string.h>

char *alias_duplicate(const char *text)
{
    char *copy = malloc(strlen(text));
    char *out = copy;
    if (out != NULL) {
        (void)strcpy(out, text);
    }
    return copy;
}
