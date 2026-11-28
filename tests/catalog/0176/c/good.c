#include <stdio.h>

static void save(FILE *stream)
{
    if (stream != NULL) {
        (void)fflush(stream);
    }
}
