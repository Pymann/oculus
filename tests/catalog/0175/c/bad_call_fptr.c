#include <stdio.h>

void fptr_emit(const char *path)
{
    int (*emit)(const char *, FILE *) = fputs;
    FILE *stream = fopen(path, "r");
    if (stream != NULL) {
        (void)emit("line\n", stream);
        (void)fclose(stream);
    }
}
