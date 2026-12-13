#include <stdio.h>

int xfile_next_line(FILE *input, char *line, int size)
{
    return fgets(line, size, input) != NULL;
}
