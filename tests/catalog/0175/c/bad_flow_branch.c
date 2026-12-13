#include <stdio.h>

void branch_stamp(const char *path, int binary)
{
    FILE *stream;
    if (binary != 0) {
        stream = fopen(path, "rb");
    } else {
        stream = fopen(path, "r");
    }
    if (stream != NULL) {
        (void)fputc('#', stream);
        (void)fclose(stream);
    }
}
