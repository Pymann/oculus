#include <stdio.h>

static void visit(const char *path, int append)
{
    FILE *stream = fopen(path, (append != 0) ? "a" : "r");
    if (stream == NULL) {
        return;
    }
    if (append != 0) {
        (void)fputs("visited\n", stream);
    }
    (void)fclose(stream);
}
