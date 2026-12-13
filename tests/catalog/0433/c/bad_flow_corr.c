#include <stdio.h>

void corr_echo(FILE *stream)
{
    char line[80];
    int failed = 0;
    if (fgets(line, sizeof line, stream) == NULL) {
        failed = 1;
    }
    (void)puts("read done");
    if (failed != 0) {
        (void)fputs(line, stderr);
    }
}
