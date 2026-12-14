#include <stdio.h>

int early_append(const char *path)
{
    FILE *input = fopen(path, "rb");
    if (input == NULL) {
        return -1;
    }
    FILE *output = fopen(path, "ab");
    if (output == NULL) {
        (void)fclose(input);
        return -1;
    }
    (void)fputc(getc(input), output);
    (void)fclose(output);
    return fclose(input);
}
