#include <stdio.h>

static int open_one(const char *path, int writing)
{
    FILE *stream;
    if (writing != 0) {
        stream = fopen(path, "w");
    } else {
        stream = fopen(path, "r");
    }
    return (stream != NULL) ? fclose(stream) : -1;
}
