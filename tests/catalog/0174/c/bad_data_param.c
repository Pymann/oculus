#include <stdio.h>

void param_check(const char *path)
{
    FILE *output = fopen(path, "w");
    FILE *input = fopen(path, "r");
    if (input != NULL) {
        (void)fclose(input);
    }
    if (output != NULL) {
        (void)fclose(output);
    }
}
