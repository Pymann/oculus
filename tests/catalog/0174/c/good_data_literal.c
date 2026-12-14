#include <stdio.h>

static int copy_byte(void)
{
    FILE *input = fopen("data.bin", "r");
    if (input == NULL) {
        return -1;
    }
    FILE *output = fopen("backup.bin", "w");
    if (output != NULL) {
        (void)fputc(getc(input), output);
        (void)fclose(output);
    }
    return fclose(input);
}
