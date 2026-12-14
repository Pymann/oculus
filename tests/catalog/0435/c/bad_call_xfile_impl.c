#include <stdio.h>
#include <string.h>

void xfile_reset_position(fpos_t *position)
{
    (void)memset(position, 0, sizeof *position);
}
