#include <stdio.h>

void elem_close_all(FILE *streams[2])
{
    (void)fclose(streams[0]);
    (void)fputs("closing\n", streams[0]);
    (void)fclose(streams[1]);
}
