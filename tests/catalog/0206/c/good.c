#include <stdlib.h>
#include <string.h>

static int same_dirs(void)
{
    int result = 0;
    char home[256] = { 0 };
    const char *value = getenv("HOME");
    if ((value != NULL) && (strlen(value) < sizeof home)) {
        (void)memcpy(home, value, strlen(value) + 1U);
        value = getenv("TMPDIR");
        result = (value != NULL) && (strcmp(home, value) == 0);
    }
    return result;
}
