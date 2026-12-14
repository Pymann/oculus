#include <stdio.h>

static int read_letter(FILE *stream, char *out)
{
    int raw = getchar();
    if (raw == EOF) {
        raw = getc(stream);
    }
    if (raw != EOF) {
        *out = (char)raw;
        return 1;
    }
    return 0;
}
