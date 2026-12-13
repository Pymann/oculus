#include <stdio.h>

int loop_count_lines(FILE *stream)
{
    char line[128];
    int count = 0;
    while (fgets(line, sizeof line, stream) != NULL) {
        ++count;
    }
    (void)printf("last line: %s", line);
    return count;
}
