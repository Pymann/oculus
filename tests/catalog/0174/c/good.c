#include <stdio.h>

static void append_copy(void)
{
    FILE *stream = fopen("log.txt", "r+");
    if (stream != NULL) {
        (void)fclose(stream);
    }
    stream = fopen("log.txt", "a");   /* the first stream is closed */
    if (stream != NULL) {
        (void)fclose(stream);
    }
}
