#include <stdio.h>

static int peek_twice(FILE *stream, int skip_first)
{
    fpos_t position;
    if (skip_first != 0) {
        (void)getc(stream);
        if (fgetpos(stream, &position) != 0) {
            return -1;
        }
    } else {
        if (fgetpos(stream, &position) != 0) {
            return -1;
        }
    }
    (void)getc(stream);
    return fsetpos(stream, &position);
}
