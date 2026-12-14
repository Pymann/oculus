#include <stdio.h>

static FILE *open_log(const char *path)
{
    return fopen(path, "a+");
}

static void log_value(const char *path, int value)
{
    FILE *stream = open_log(path);
    if (stream != NULL) {
        (void)fprintf(stream, "%d\n", value);
        (void)fclose(stream);
    }
}
