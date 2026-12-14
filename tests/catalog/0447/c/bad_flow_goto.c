#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int goto_store(const char *text, FILE *output)
{
    char *copy = malloc(strlen(text) + 1U);
    if (copy == NULL) {
        return -1;
    }
    (void)strcpy(copy, text);
    if (fputs(copy, output) == EOF) {
        goto failed;
    }
    free(copy);
    return 0;
failed:
    free(copy);
    (void)fprintf(stderr, "could not write %s\n", copy);
    return -1;
}
