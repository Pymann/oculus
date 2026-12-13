#include <stdio.h>

void puts_copy(FILE *input, FILE *output)
{
    char line[256];
    while (fgets(line, (int)sizeof line, input) != NULL) {
        (void)fputs(line, output);
    }
}
