#include <stdio.h>
#include <string.h>

static void trim(char *buffer, int size, FILE *stream)
{
    if (fgets(buffer, size, stream) != NULL) {
        size_t length = strlen(buffer);
        if ((length > 0U) && (buffer[length - 1U] == '\n')) {
            buffer[length - 1U] = '\0';
        }
    }
}
