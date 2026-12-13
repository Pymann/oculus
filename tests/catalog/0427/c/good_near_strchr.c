#include <string.h>

static void strchr_cut(char *line)
{
    char *end = strchr(line, '\n');
    if (end != NULL) {
        *end = '\0';
    }
}
