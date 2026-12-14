#include <stdio.h>

static fpos_t saved_position;

int global_restore(FILE *stream)
{
    return fsetpos(stream, &saved_position);
}
