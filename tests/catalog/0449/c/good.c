#include <stdlib.h>

struct point { double x; double y; };

struct point *make_point(void)
{
    struct point *result = malloc(sizeof *result);
    return result;
}

struct point *make_points(size_t count)
{
    return calloc(count, sizeof(struct point));
}
