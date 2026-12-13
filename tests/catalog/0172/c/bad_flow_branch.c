#include <stdio.h>

int branch_peek(const char *path, int rewind_after)
{
    int item;
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        return -1;
    }
    item = getc(input);
    if (rewind_after) {
        rewind(input);
        return item;
    } else {
        (void)fclose(input);
    }
    return item;
}
