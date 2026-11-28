#include <stdio.h>

static void finish(FILE *stream, const char *next)
{
    (void)fflush(stream);
    (void)fclose(stream);
    FILE *other = fopen(next, "w");
    if (other != NULL) {
        (void)fclose(other);
    }
}
