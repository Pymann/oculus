#include <stdio.h>

static void write_parts(const char *const names[], int count)
{
    FILE *stream = NULL;
    for (int i = 0; i < count; i++) {
        stream = fopen(names[i], "w");
        if (stream == NULL) {
            continue;
        }
        (void)fprintf(stream, "%d\n", i);
        (void)fclose(stream);
    }
}
