#include <stdlib.h>
#include <string.h>

int early_enabled(const char *name)
{
    const char *value = getenv(name);
    if (value == NULL) {
        return -1;
    }
    if (getenv("STRICT_MODE") == NULL) {
        return 0;
    }
    return strcmp(value, "yes") == 0;
}
