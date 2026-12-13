#include <stdio.h>
#include <string.h>

static void chop(char *text)
{
    text[strlen(text) - 1U] = '\0';
}

void helper_load(char *buffer, int size, FILE *stream)
{
    if (fgets(buffer, size, stream) != NULL) {
        chop(buffer);
    }
}
