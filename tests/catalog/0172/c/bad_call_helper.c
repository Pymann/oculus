#include <stdio.h>

static FILE *open_log(const char *path)
{
    return fopen(path, "a");
}

int helper_log_line(const char *path, const char *line)
{
    FILE *log = open_log(path);
    if (log == NULL) {
        return -1;
    }
    return fputs(line, log);
}
