#include <stdio.h>

int scanf_pair(FILE *input, int *left, int *right)
{
    char line[64];
    if (fgets(line, (int)sizeof line, input) == NULL) {
        return -1;
    }
    return (sscanf(line, "%d %d", left, right) == 2) ? 0 : -1;
}
