#include <stdio.h>

static void touch_rounds(const char *path, int rounds)
{
    for (int i = 0; i < rounds; i++) {
        FILE *input = fopen(path, "r");
        int first = EOF;
        if (input != NULL) {
            first = getc(input);
            (void)fclose(input);
        }
        FILE *output = fopen(path, "a");
        if (output != NULL) {
            (void)fputc(first, output);
            (void)fclose(output);
        }
    }
}
