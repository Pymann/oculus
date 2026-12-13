#include <string.h>

void direct_rename(const char *name)
{
    char *target = "default-name";
    (void)strcpy(target, name);
}
