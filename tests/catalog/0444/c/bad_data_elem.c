#include <limits.h>

int elem_below_lowest(void)
{
    int bounds[2] = { INT_MIN, INT_MAX };
    return bounds[0] - 1;
}
