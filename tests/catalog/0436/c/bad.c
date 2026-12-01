#include <stdio.h>

FILE *create_once(const char *path)
{
    FILE *probe = fopen(path, "r");
    if (probe != NULL) {
        (void)fclose(probe);
        return NULL;
    }
    return fopen(path, "w");
}
