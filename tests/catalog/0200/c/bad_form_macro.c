#include <string.h>

#define MACRO_CMD_STOP "stop"

int macro_is_stop(const char *line)
{
    return memcmp(line, MACRO_CMD_STOP, sizeof MACRO_CMD_STOP) == 0;
}
