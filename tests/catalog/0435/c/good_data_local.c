#include <stdio.h>

static int restore_copy(FILE *stream)
{
    fpos_t original;
    fpos_t copy;
    if (fgetpos(stream, &original) != 0) {
        return -1;
    }
    copy = original;
    (void)getc(stream);
    return fsetpos(stream, &copy);
}
