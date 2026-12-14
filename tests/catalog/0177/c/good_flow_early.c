#include <stdio.h>

static int store(FILE *stream, const char *text)
{
    if (fputs(text, stream) == EOF) {
        (void)fclose(stream);
        return -1;
    }
    (void)fputc('\n', stream);
    return fclose(stream);
}
