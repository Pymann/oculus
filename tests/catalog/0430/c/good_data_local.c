#include <stdio.h>

void local_table_row(const char *name, int value, int wide)
{
    char pattern[24];
    (void)snprintf(pattern, sizeof pattern, "%%-%ds %%d\n", (wide != 0) ? 20 : 8);
    (void)printf(pattern, name, value);
}
