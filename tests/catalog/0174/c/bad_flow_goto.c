#include <stdio.h>

int goto_rewrite(const char *path)
{
    int result = -1;
    FILE *output = NULL;
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        goto done;
    }
    output = fopen(path, "w");
    if (output == NULL) {
        goto close_input;
    }
    result = fputc(getc(input), output);
    (void)fclose(output);
close_input:
    (void)fclose(input);
done:
    return result;
}
