#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>

int owner_same(void)
{
    int result = 0;
    const char *value = getenv("HOME");
    char *home = (value != NULL) ? strdup(value) : NULL;
    if (home != NULL) {
        value = getenv("PWD");
        result = (value != NULL) && (strcmp(home, value) == 0);
        free(home);
    }
    return result;
}
