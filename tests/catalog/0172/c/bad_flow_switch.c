#include <stdlib.h>
#include <string.h>

int switch_store(int kind, const char *text)
{
    char *copy = malloc(strlen(text) + 1U);
    if (copy == NULL) {
        return -1;
    }
    (void)strcpy(copy, text);
    switch (kind) {
    case 0:
        free(copy);
        return 0;
    case 1:
        return 1;
    default:
        free(copy);
        break;
    }
    return 2;
}
