#include <stdio.h>
#include <string.h>

static void show_last(FILE *stream)
{
    char line[128];
    while (fgets(line, sizeof line, stream) != NULL) {
    }
    (void)memset(line, 0, sizeof line);
    (void)printf("last line: %s\n", line);
}
