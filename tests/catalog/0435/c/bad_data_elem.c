#include <stdio.h>

int elem_restore(FILE *stream)
{
    fpos_t marks[4];
    if (fgetpos(stream, &marks[0]) != 0) {
        return -1;
    }
    (void)getc(stream);
    return fsetpos(stream, &marks[1]);
}
