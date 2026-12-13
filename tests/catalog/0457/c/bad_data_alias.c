#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>

int alias_set_user(const char *user)
{
    char line[80];
    char *entry = line;
    (void)snprintf(line, sizeof line, "USER_NAME=%s", user);
    return putenv(entry);
}
