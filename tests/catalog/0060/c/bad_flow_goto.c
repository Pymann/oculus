#include <stdio.h>

int goto_read_header(FILE *stream)
{
    int version;
    if (stream == NULL) {
        goto done;
    }
    version = fgetc(stream);
done:
    return version;
}
