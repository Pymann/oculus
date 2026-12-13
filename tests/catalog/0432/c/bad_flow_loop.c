#include <stdio.h>
#include <string.h>

int loop_count_lines(FILE *stream)
{
    char line[128];
    int count = 0;
    while (fgets(line, (int)sizeof line, stream) != NULL) {
        if (line[strlen(line) - 1U] == '\n') {
            count++;
        }
    }
    return count;
}
