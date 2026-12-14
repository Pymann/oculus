#include <stdio.h>

static FILE *open_for_reading(const char *path)
{
    return fopen(path, "r");
}

int helper_first_byte(void)
{
    int first;
    FILE *input = open_for_reading("/dev/stdin");
    if (input == NULL) {
        return -1;
    }
    first = getc(input);
    (void)fclose(input);
    return first;
}
