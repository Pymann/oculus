#include <stdio.h>

int early_note(const char *path, const char *text)
{
    FILE *stream = fopen(path, "r");
    if (stream == NULL) {
        return -1;
    }
    if (fputs(text, stream) == EOF) {
        (void)fclose(stream);
        return -1;
    }
    return fclose(stream);
}
