#include <stdio.h>

static FILE *open_input(const char *path)
{
    return fopen(path, "r");
}

void helper_report(const char *path, int value)
{
    FILE *stream = open_input(path);
    if (stream != NULL) {
        (void)fprintf(stream, "%d\n", value);
        (void)fclose(stream);
    }
}
