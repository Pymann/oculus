#include <stdio.h>
#include <string.h>

int local_has_newline(FILE *stream)
{
    char line[80];
    if (fgets(line, (int)sizeof line, stream) == NULL) {
        return 0;
    }
    size_t length = strlen(line);
    return line[length - 1U] == '\n';
}
