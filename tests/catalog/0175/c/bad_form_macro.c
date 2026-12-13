#include <stdio.h>

#define WRITE_LINE(s, text) ((void)fputs((text), (s)))

void macro_mark(const char *path)
{
    FILE *stream = fopen(path, "r");
    if (stream != NULL) {
        WRITE_LINE(stream, "done\n");
        (void)fclose(stream);
    }
}
