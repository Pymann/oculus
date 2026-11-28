#define _XOPEN_SOURCE 700
#include <stdlib.h>
#include <string.h>

static int set_mode(const char *mode)
{
    static char entry[64] = "MODE=";
    int result = -1;
    const size_t length = strlen(mode);
    if (length < (sizeof entry - 5U)) {
        (void)memcpy(&entry[5], mode, length + 1U);
        result = putenv(entry);
    }
    return result;
}

static int set_level(const char *level)
{
    return setenv("LEVEL", level, 1);
}
