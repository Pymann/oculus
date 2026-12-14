#include <stdio.h>
#include <string.h>

static char *read_text(char *buffer, int size, FILE *stream)
{
    return fgets(buffer, size, stream);
}

void wrap_load(char *buffer, int size, FILE *stream)
{
    if (read_text(buffer, size, stream) != NULL) {
        buffer[strlen(buffer) - 1U] = '\0';
    }
}
