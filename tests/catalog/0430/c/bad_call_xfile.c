#include <stdio.h>

int xfile_next_line(FILE *input, char *line, int size);

void xfile_show(FILE *input)
{
    char line[128];
    if (xfile_next_line(input, line, (int)sizeof line) != 0) {
        (void)printf(line);
    }
}
