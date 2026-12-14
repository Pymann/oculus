#include <stdio.h>

int elem_is_comment(FILE *stream)
{
    char line[100];
    if (fgets(line, sizeof line, stream) == NULL) {
        return line[0] == '#';
    }
    return 0;
}
