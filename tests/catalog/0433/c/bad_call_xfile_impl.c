#include <stdio.h>

int xfile_read_line(char *buffer, int size, FILE *stream)
{
    return (fgets(buffer, size, stream) != NULL) ? 0 : -1;
}
