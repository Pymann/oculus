#include <stdio.h>

int branch_update(const char *path, int rewrite)
{
    FILE *input = fopen(path, "r");
    if (input == NULL) {
        return -1;
    }
    if (rewrite != 0) {
        FILE *output = fopen(path, "w");
        if (output != NULL) {
            (void)fclose(output);
        }
    }
    return fclose(input);
}
