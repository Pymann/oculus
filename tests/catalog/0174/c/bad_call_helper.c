#include <stdio.h>

static FILE *open_reader(const char *path)
{
    return fopen(path, "r");
}

void helper_patch(const char *path)
{
    FILE *input = open_reader(path);
    FILE *output = fopen(path, "a");
    if (output != NULL) {
        (void)fclose(output);
    }
    if (input != NULL) {
        (void)fclose(input);
    }
}
