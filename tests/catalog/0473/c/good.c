#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *duplicate(const char *text)
{
    size_t size = strlen(text) + 1U;
    char *copy = malloc(size);
    if (copy != NULL) {
        (void)memcpy(copy, text, size);
    }
    return copy;
}

void label(char *buffer, size_t size, int number)
{
    (void)snprintf(buffer, size, "item %d", number);
}
