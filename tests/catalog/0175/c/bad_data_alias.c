#include <stdio.h>

void alias_append(const char *path)
{
    FILE *input = fopen(path, "r");
    FILE *output = input;
    if (output != NULL) {
        (void)fputs("end\n", output);
        (void)fclose(input);
    }
}
