#include <stdio.h>
#include <string.h>

static void trim(char *buffer, int size, FILE *stream)
{
    if (fgets(buffer, size, stream) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
    }
}
