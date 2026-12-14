#include <stdio.h>
#include <string.h>

static int count_lines(FILE *stream)
{
    char line[128];
    int count = 0;
    while (fgets(line, (int)sizeof line, stream) != NULL) {
        size_t length = strlen(line);
        if ((length != 0U) && (line[length - 1U] == '\n')) {
            count++;
        }
    }
    return count;
}
