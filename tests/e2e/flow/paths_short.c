/* OC-0473 on the path engine: memory of strlen(s) bytes from malloc gets the
   string s with its null (strcpy, memcpy of the length plus one), also through
   a copy of the pointer and a length variable.  One byte more is fine. */
#include <stdlib.h>
#include <string.h>

char *direct(const char *text)
{
    char *copy = malloc(strlen(text));
    if (copy != NULL) {
        (void)strcpy(copy, text);
    }
    return copy;
}

char *through_length(const char *text)
{
    size_t length = strlen(text);
    char *copy = malloc(length);
    char *out = copy;
    if (out == NULL) {
        return NULL;
    }
    (void)memcpy(out, text, length + 1U);
    return copy;
}

char *enough(const char *text)
{
    char *copy = malloc(strlen(text) + 1U);
    if (copy != NULL) {
        (void)strcpy(copy, text);
    }
    return copy;
}

char *other_text(const char *text, const char *name)
{
    char *copy = malloc(strlen(text));
    if (copy != NULL) {
        (void)memcpy(copy, name, strlen(text));
    }
    return copy;
}
