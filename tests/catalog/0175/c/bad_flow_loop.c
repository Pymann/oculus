#include <stdio.h>

void loop_fill(const char *path, int count)
{
    FILE *stream = fopen(path, "r");
    if (stream == NULL) {
        return;
    }
    for (int i = 0; i < count; i++) {
        (void)putc('0', stream);
    }
    (void)fclose(stream);
}
