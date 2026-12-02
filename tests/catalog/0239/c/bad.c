#include <stdio.h>

int count_lines(const char *name)
{
    FILE *file = fopen(name, "r");
    int lines = 0;
    int ch;
    while ((ch = fgetc(file)) != EOF) {
        lines += (ch == '\n');
    }
    (void)fclose(file);
    return lines;
}
