#include <stdio.h>

static void echo_line(FILE *stream)
{
    char line[80];
    if (fgets(line, sizeof line, stream) != NULL) {
        (void)puts(line);
    } else {
        (void)puts("<end of input>");
    }
}
