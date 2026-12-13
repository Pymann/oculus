#include <stdio.h>

void alias_log(FILE *input)
{
    char line[100];
    const char *view = line;
    if (fgets(line, (int)sizeof line, input) != NULL) {
        (void)fprintf(stdout, view);
    }
}
