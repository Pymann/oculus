#include <string.h>

static const char global_guest[] = "guest";

int global_is_guest(const char *name)
{
    return memcmp(name, global_guest, sizeof global_guest) == 0;
}
