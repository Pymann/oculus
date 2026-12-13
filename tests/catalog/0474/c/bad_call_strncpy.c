#include <string.h>

size_t strncpy_name(const char *source)
{
    char name[8];
    (void)strncpy(name, source, sizeof name);   /* no null if source has 8 or more characters */
    return strlen(name);
}
