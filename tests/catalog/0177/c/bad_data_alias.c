#include <stdio.h>

void alias_close(FILE *stream)
{
    FILE *copy = stream;
    (void)fclose(stream);
    (void)fflush(copy);
}
