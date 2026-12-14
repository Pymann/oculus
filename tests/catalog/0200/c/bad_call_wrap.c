#include <string.h>

static int same_bytes(const void *left, const void *right, size_t size)
{
    return memcmp(left, right, size) == 0;
}

int wrap_is_quit(const char *line)
{
    return same_bytes(line, "quit", 5U);
}
