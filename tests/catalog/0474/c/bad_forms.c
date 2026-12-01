#include <string.h>

static const char prefix[4] = "cfg_";

int has_prefix(const char *name)
{
    return strcmp(name, prefix) == 0;
}
