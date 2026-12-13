#include <stdio.h>

static FILE *open_daily_log(int day)
{
    char path[64];
    (void)snprintf(path, sizeof path, "%s/day%02d.log", "logs", day);
    return fopen(path, "a");
}
