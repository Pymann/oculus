#include <stdio.h>
#include <string.h>

void ptr_trim(char *buffer, int size, FILE *stream)
{
    if (fgets(buffer, size, stream) != NULL) {
        char *last = buffer + strlen(buffer) - 1;
        if (*last == '\n') {
            *last = '\0';
        }
    }
}
