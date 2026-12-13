#include <stdio.h>

void loop_copy(FILE *input, FILE *output)
{
    char line[256];
    while (fgets(line, (int)sizeof line, input) != NULL) {
        (void)fprintf(output, line);
    }
}
