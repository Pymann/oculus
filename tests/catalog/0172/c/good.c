#include <stdio.h>
#include <stdlib.h>

int first_byte(const char *path)
{
    int item;
    FILE *stream = fopen(path, "rb");
    if (stream == NULL) {
        return -1;
    }
    item = getc(stream);
    (void)fclose(stream);
    return item;
}

char *make_name(size_t size)
{
    return malloc(size);   /* ownership goes to the caller */
}
