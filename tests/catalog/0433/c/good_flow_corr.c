#include <stdio.h>

static void echo_if_read(FILE *stream)
{
    char line[80];
    const int ok = (fgets(line, sizeof line, stream) != NULL);
    (void)puts("read done");
    if (ok != 0) {
        (void)fputs(line, stdout);
    }
}
