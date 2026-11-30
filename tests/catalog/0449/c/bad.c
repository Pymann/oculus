#include <stdlib.h>

struct point { double x; double y; };

struct point *make_point(void)
{
    struct point *result = malloc(sizeof result);
    return result;
}
