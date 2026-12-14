#include <stdio.h>

void fptr_finish(FILE *stream)
{
    int (*closer)(FILE *) = fclose;
    (void)closer(stream);
    (void)fflush(stream);
}
