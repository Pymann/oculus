#include <stdio.h>

static int save(const char *path, const char *text)
{
    int result = -1;
    FILE *stream = fopen(path, "w");
    if (stream == NULL) {
        goto done;
    }
    if (fputs(text, stream) == EOF) {
        goto close;
    }
    result = 0;
close:
    if (fclose(stream) != 0) {
        result = -1;
    }
done:
    return result;
}
