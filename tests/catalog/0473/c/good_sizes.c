#include <stdlib.h>
#include <string.h>

void greet(void (*show)(const char *))
{
    char word[6];
    (void)strcpy(word, "hello");
    show(word);
}

char *duplicate(const char *text)
{
    char *copy = malloc(strlen(text) + 1U);
    if (copy != NULL) {
        (void)strcpy(copy, text);
    }
    return copy;
}
