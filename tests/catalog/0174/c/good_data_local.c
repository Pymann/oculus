#include <stdio.h>

static int compare_heads(const char *path)
{
    FILE *first = fopen(path, "r");
    FILE *second = fopen(path, "r");
    int same = 0;
    if ((first != NULL) && (second != NULL)) {
        same = (getc(first) == getc(second));
    }
    if (first != NULL) {
        (void)fclose(first);
    }
    if (second != NULL) {
        (void)fclose(second);
    }
    return same;
}
