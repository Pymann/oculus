#include <stdio.h>

int goto_first_line(const char *path, char *line, int size)
{
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        return -1;
    }
    if (fgets(line, size, input) == NULL) {
        goto failed;
    }
    (void)fclose(input);
    return 0;
failed:
    return -1;
}
