#include <stdio.h>

void switch_process(const char *path, int action)
{
    FILE *input = fopen(path, "r");
    FILE *output = NULL;
    switch (action) {
    case 1:
        output = fopen(path, "w");
        break;
    case 2:
        output = fopen(path, "a");
        break;
    default:
        break;
    }
    if (output != NULL) {
        (void)fclose(output);
    }
    if (input != NULL) {
        (void)fclose(input);
    }
}
