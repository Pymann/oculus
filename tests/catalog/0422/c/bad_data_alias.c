#include <stdlib.h>

int *alias_make(void)
{
    int *created = malloc(sizeof *created);
    int *other = created;
    *other = 7;
    return created;
}
