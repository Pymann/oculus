#include <stdlib.h>
#include <string.h>

int count_words(const char *text)
{
    int words = 0;
    char *copy = malloc(strlen(text) + 1);
    if (copy == NULL) {
        return -1;
    }
    (void)strcpy(copy, text);
    for (char *word = strtok(copy, " "); word != NULL; word = strtok(NULL, " ")) {
        words++;
    }
    return words;
}
