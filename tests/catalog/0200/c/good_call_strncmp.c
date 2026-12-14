#include <string.h>

int strncmp_is_prefix(const char *line)
{
    return strncmp(line, "GET ", 4U) == 0;
}
