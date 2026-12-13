#include <stdlib.h>
#include <string.h>

static const char *env_or_empty(const char *name)
{
    const char *value = getenv(name);
    return (value != NULL) ? value : "";
}

int wrap_same_path(void)
{
    const char *first = env_or_empty("PATH");
    const char *second = env_or_empty("SAVED_PATH");
    return strcmp(first, second) == 0;
}
