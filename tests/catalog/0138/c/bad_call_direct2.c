#include <stdio.h>

void direct_add_suffix(void)
{
    char name[64] = "report";
    (void)snprintf(name, sizeof name, "%s.bak", name);
    (void)puts(name);
}
