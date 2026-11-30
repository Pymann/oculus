#include <stdlib.h>

struct point { double x; double y; };

struct point *make_point(void)
{
    struct point *result = (struct point *)malloc(sizeof(float));
    return result;
}
