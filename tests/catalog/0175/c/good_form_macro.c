#include <stdio.h>

#define UPDATE_MODE "rb+"

static void patch(const char *path)
{
    FILE *stream = fopen(path, UPDATE_MODE);
    if (stream != NULL) {
        (void)fputc('!', stream);
        (void)fclose(stream);
    }
}
