#include <stdio.h>
#include <string.h>

int early_read_name(char *name, int size)
{
    if (fgets(name, size, stdin) == NULL) {
        return -1;
    }
    name[strlen(name) - 1U] = '\0';
    return 0;
}
