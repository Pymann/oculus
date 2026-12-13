#include <stdio.h>

static int read_byte(FILE *stream, char *out)
{
    char value = (char)getc(stream);
    if (feof(stream) || ferror(stream)) {
        return 0;
    }
    *out = value;
    return 1;
}
