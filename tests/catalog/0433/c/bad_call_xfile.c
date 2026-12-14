#include <stdio.h>

int xfile_read_line(char *buffer, int size, FILE *stream);

void xfile_echo(FILE *stream)
{
    char line[80];
    if (xfile_read_line(line, (int)sizeof line, stream) != 0) {
        (void)fprintf(stderr, "partial: %s\n", line);
    }
}
