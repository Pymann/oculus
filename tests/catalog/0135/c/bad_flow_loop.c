#include <stdio.h>

static const char *loop_last_line;

int loop_read_lines(FILE *input)
{
    int count = 0;
    for (;;) {
        char line[80];
        if (fgets(line, (int)sizeof line, input) == NULL) {
            break;
        }
        loop_last_line = line;
        count++;
    }
    return count;
}
