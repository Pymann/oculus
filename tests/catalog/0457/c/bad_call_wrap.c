#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>

static int env_put(char *entry)
{
    return putenv(entry);
}

int wrap_set_lang(const char *lang)
{
    char entry[32];
    (void)snprintf(entry, sizeof entry, "LANG=%s", lang);
    return env_put(entry);
}
