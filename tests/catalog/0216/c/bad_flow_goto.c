#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

int goto_load(const char *name, long *value)
{
    char line[32];
    int result = 0;
    FILE *file = fopen(name, "r");
    if (file == NULL) {
        return -1;
    }
    if (fgets(line, (int)sizeof line, file) == NULL) {
        result = -2;
        goto done;
    }
    errno = 0;
    *value = strtol(line, NULL, 10);
done:
    (void)fclose(file);
    if (errno == ERANGE) {
        result = -3;
    }
    return result;
}
