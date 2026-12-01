#include <stdio.h>

void echo(FILE *input)
{
    char line[128];
    if (fgets(line, (int)sizeof line, input) != NULL) {
        (void)printf(line);
    }
}
