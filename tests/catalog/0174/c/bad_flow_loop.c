#include <stdio.h>

int loop_mirror(const char *path, int rounds)
{
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        return -1;
    }
    for (int i = 0; i < rounds; i++) {
        FILE *output = fopen(path, "a");
        if (output != NULL) {
            (void)fputc(getc(input), output);
            (void)fclose(output);
        }
    }
    return fclose(input);
}
