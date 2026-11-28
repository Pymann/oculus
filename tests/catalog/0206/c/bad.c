#include <stdlib.h>
#include <string.h>

int same_dirs(void)
{
    const char *home = getenv("HOME");
    const char *temp = getenv("TMPDIR");
    if ((home == NULL) || (temp == NULL)) {
        return 0;
    }
    return strcmp(home, temp) == 0;
}
