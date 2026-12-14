#include <stdio.h>
#include <string.h>

static void trim(char *buffer, int size, FILE *stream)
{
    if ((fgets(buffer, size, stream) != NULL) && (buffer[0] != '\0')) {
        buffer[strlen(buffer) - 1U] = '\0';
    }
}
