#include <stdio.h>

FILE *xfile_open_input(const char *path);

FILE *xfile_open_output(const char *path)
{
    return fopen(path, "w");
}

int xfile_first_char(const char *path)
{
    int item;
    FILE *input = xfile_open_input(path);
    if (input == NULL) {
        return -1;
    }
    item = getc(input);
    return item;
}
