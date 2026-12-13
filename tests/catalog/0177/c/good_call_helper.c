#include <stdio.h>

static FILE *close_and_clear(FILE *stream)
{
    (void)fclose(stream);
    return NULL;
}

static void finish(FILE *stream)
{
    stream = close_and_clear(stream);
    if (stream != NULL) {
        (void)fflush(stream);
    }
}
