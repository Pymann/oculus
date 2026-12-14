#include <stdio.h>

int xfile_env_put(char *entry);

int xfile_set_tz(const char *zone)
{
    char entry[40];
    (void)snprintf(entry, sizeof entry, "TZ=%s", zone);
    return xfile_env_put(entry);
}
