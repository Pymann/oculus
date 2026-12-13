#include <stdio.h>

static void log_status(FILE *stream, int failed)
{
    if (failed != 0) {
        (void)fclose(stream);
        stream = NULL;
    }
    if (stream != NULL) {
        (void)fputs("status\n", stream);
        (void)fclose(stream);
    }
}
