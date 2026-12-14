#include <stdio.h>

int loop_skip_back(FILE *stream, int skip)
{
    fpos_t position;
    int index;
    for (index = 0; index < skip; ++index) {
        if (fgetpos(stream, &position) != 0) {
            return -1;
        }
        (void)getc(stream);
    }
    return fsetpos(stream, &position);
}
