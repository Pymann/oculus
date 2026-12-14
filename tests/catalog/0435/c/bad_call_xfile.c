#include <stdio.h>

void xfile_reset_position(fpos_t *position);

int xfile_restart(FILE *stream)
{
    fpos_t position;
    xfile_reset_position(&position);
    return fsetpos(stream, &position);
}
