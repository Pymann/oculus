#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int copied_same(void)
{
    char home[256];
    const char *value = getenv("HOME");
    if (value == NULL) {
        return 0;
    }
    (void)snprintf(home, sizeof home, "%s", value);
    value = getenv("PWD");
    return (value != NULL) && (strcmp(home, value) == 0);
}
