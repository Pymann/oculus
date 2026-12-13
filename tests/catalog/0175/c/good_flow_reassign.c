#include <stdio.h>

static void rewrite(const char *path)
{
    FILE *stream = fopen(path, "r");
    int first = EOF;
    if (stream != NULL) {
        first = getc(stream);
        (void)fclose(stream);
    }
    stream = fopen(path, "w");
    if (stream != NULL) {
        (void)fputc(first, stream);
        (void)fclose(stream);
    }
}
