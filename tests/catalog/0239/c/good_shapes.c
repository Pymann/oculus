#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void keep(char **slot, size_t size);

int first(const char *name)
{
    FILE *file;
    int item = EOF;
    if ((file = fopen(name, "r")) != NULL) {
        item = fgetc(file);
        (void)fclose(file);
    }
    return item;
}

void store(char **slot, size_t size)
{
    char *data = malloc(size);
    *slot = data;    /* handed on: the owner checks */
}

char *copy_of(const char *text)
{
    char *copy = malloc(strlen(text) + 1U);
    if (!copy) {
        return NULL;
    }
    return strcpy(copy, text);
}
