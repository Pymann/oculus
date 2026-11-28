#include <stdio.h>

static void reread(FILE *stream)
{
    fpos_t position = { 0 };
    if (fgetpos(stream, &position) == 0) {
        (void)getc(stream);
        (void)fsetpos(stream, &position);
    }
}
