#include <stdio.h>
#include <string.h>

int switch_seek(FILE *stream, int mode)
{
    fpos_t position;
    switch (mode) {
    case 0:
        if (fgetpos(stream, &position) != 0) {
            return -1;
        }
        break;
    default:
        (void)memset(&position, 0, sizeof position);
        break;
    }
    return fsetpos(stream, &position);
}
