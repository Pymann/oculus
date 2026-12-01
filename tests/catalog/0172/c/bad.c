#include <stdio.h>

int first_byte(const char *path)
{
    int item;
    FILE *stream = fopen(path, "rb");
    if (stream == NULL) {
        return -1;
    }
    item = getc(stream);
    if (item == EOF) {
        return -1;
    }
    (void)fclose(stream);
    return item;
}
