#include <stdio.h>

int count_lines(const char *name)
{
    FILE *file = fopen(name, "r");
    int lines = 0;
    if (file == NULL) {
        return -1;
    }
    for (int ch = fgetc(file); ch != EOF; ch = fgetc(file)) {
        lines += (ch == '\n');
    }
    (void)fclose(file);
    return lines;
}

FILE *open_log(const char *name)
{
    return fopen(name, "a");   /* returned: the caller checks */
}
