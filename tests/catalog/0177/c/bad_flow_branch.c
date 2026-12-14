#include <stdio.h>

void branch_log(FILE *stream, int failed)
{
    if (failed != 0) {
        (void)fclose(stream);
    }
    (void)fputs("status\n", stream);
}
