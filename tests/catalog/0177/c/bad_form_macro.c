#include <stdio.h>

#define CLOSE_STREAM(s) ((void)fclose(s))

void macro_finish(FILE *stream)
{
    CLOSE_STREAM(stream);
    (void)fputc('\n', stream);
}
