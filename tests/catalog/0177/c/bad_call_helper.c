#include <stdio.h>

static void close_log(FILE *stream)
{
    (void)fputs("bye\n", stream);
    (void)fclose(stream);
}

void helper_finish(FILE *stream)
{
    close_log(stream);
    (void)fputs("after\n", stream);
}
