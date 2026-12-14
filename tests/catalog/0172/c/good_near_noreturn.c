#include <stdio.h>
#include <stdlib.h>

int noreturn_check(const char *path)
{
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        return -1;
    }
    if (getc(input) == EOF) {
        (void)fputs("empty input\n", stderr);
        exit(EXIT_FAILURE);
    }
    (void)fclose(input);
    return 0;
}
