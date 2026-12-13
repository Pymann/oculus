#include <stdio.h>

static int count_comments(FILE *stream)
{
    char line[128];
    int count = 0;
    while (fgets(line, sizeof line, stream) != NULL) {
        if (line[0] == '#') {
            ++count;
        }
    }
    return count;
}
