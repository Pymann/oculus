#include <stdlib.h>

struct point { double x; double y; };

char *make_name(void)
{
    char *name = malloc(4);
    return name;
}

struct point *grow(struct point *old)
{
    return realloc(old, 4 * sizeof *old);
}
