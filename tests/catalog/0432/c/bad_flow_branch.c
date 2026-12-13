#include <stdio.h>
#include <string.h>

void branch_read(char *buffer, int size, FILE *stream, int keep_newline)
{
    if (fgets(buffer, size, stream) != NULL) {
        if (keep_newline == 0) {
            buffer[strlen(buffer) - 1U] = '\0';
        }
    }
}
