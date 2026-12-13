#include <stdio.h>
#include <string.h>

static void clear_position(fpos_t *position)
{
    (void)memset(position, 0, sizeof *position);
}

int helper_rewind(FILE *stream)
{
    fpos_t position;
    clear_position(&position);
    return fsetpos(stream, &position);
}
