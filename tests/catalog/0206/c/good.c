#include <stdlib.h>
#include <string.h>

int same_dirs(void)
{
    char home[256];
    const char *value = getenv("HOME");
    if ((value == NULL) || (strlen(value) >= sizeof home)) {
        return 0;
    }
    (void)strcpy(home, value);
    value = getenv("TMPDIR");
    return (value != NULL) && (strcmp(home, value) == 0);
}
