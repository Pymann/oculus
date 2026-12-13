#include <stdio.h>

int discard_save(const char *name, int value)
{
    FILE *file = fopen(name, "w");
    if (file == NULL) {
        return -1;
    }
    (void)fprintf(file, "%d\n", value);
    fclose(file);
    return 0;
}
