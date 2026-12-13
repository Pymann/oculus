#include <stdio.h>

static int bump_first(const char *path)
{
    FILE *stream = fopen(path, "rb+");
    if (stream == NULL) {
        return -1;
    }
    int first = getc(stream);
    if ((first != EOF) && (fseek(stream, 0L, SEEK_SET) == 0)) {
        (void)fputc(first + 1, stream);
    }
    return fclose(stream);
}
