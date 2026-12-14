#include <stdio.h>

static int remember(FILE *stream, fpos_t *position)
{
    return fgetpos(stream, position);
}

static int reread_char(FILE *stream)
{
    fpos_t position;
    int first;
    if (remember(stream, &position) != 0) {
        return -1;
    }
    first = getc(stream);
    (void)fsetpos(stream, &position);
    return first;
}
