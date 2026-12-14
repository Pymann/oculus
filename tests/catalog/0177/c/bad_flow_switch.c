#include <stdio.h>

void switch_finish(FILE *stream, int mode)
{
    switch (mode) {
    case 0:
        (void)fclose(stream);
        /* falls through */
    case 1:
        (void)fflush(stream);
        break;
    default:
        break;
    }
}
