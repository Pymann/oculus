#include <string.h>

int alias_is_start(const char *command)
{
    const char *word = "start";
    return memcmp(command, word, 6U) == 0;
}
