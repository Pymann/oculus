#include <stdio.h>
#include <string.h>

int alias_restart(FILE *stream)
{
    fpos_t position;
    fpos_t *view = &position;
    (void)memset(view, 0, sizeof *view);
    (void)getc(stream);
    return fsetpos(stream, &position);
}
