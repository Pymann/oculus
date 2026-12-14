#include <stdio.h>

int branch_retry(FILE *stream, int remember)
{
    fpos_t position;
    if (remember != 0) {
        if (fgetpos(stream, &position) != 0) {
            return -1;
        }
    }
    (void)getc(stream);
    return fsetpos(stream, &position);
}
