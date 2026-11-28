#include <stdio.h>

void append_copy(void)
{
    FILE *input = fopen("log.txt", "r");
    FILE *output = fopen("log.txt", "a");
    if (input != NULL) {
        (void)fclose(input);
    }
    if (output != NULL) {
        (void)fclose(output);
    }
}
