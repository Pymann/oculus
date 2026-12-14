#include <stdio.h>

FILE *xfile_open_output(const char *path);

FILE *xfile_open_input(const char *path)
{
    return fopen(path, "r");
}

int xfile_write_char(const char *path, int item)
{
    FILE *output = xfile_open_output(path);
    if (output == NULL) {
        return -1;
    }
    return putc(item, output);
}
